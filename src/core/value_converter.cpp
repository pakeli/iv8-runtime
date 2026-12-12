#include "iv8/value_converter.h"
#include "iv8/access_origin.h"
#include "iv8/access_summary.h"

#include <bit>
#include <cmath>
#include <cstdint>
#include <string>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

namespace py = pybind11;

namespace iv8 {

namespace {

py::object convert_number(double value) {
    const bool integral = std::isfinite(value) && std::trunc(value) == value;
    if (!integral || (value == 0.0 && std::signbit(value))) return py::float_(value);
    PyObject* number = PyLong_FromDouble(value);
    if (number == nullptr) throw py::error_already_set();
    return py::reinterpret_steal<py::object>(number);
}

// Extract only native data while the GIL is released. V8 returns the least
// significant word first, independent of the platform's byte order.
struct BigIntWords {
    int negative = 0;
    std::vector<std::uint64_t> words;
};

BigIntWords extract_bigint(v8::Local<v8::BigInt> value) {
    BigIntWords result;
    int count = value->WordCount();
    if (count > 0) {
        result.words.resize(count);
        value->ToWordsArray(&result.negative, &count, result.words.data());
    }
    return result;
}

py::object bigint_to_py(const BigIntWords& value) {
    if (value.words.empty()) return py::int_(0);
    py::object magnitude;
    if (value.words.size() == 1) {
        magnitude = py::int_(value.words.front());
    } else {
        // int.from_bytes is available across all supported CPython versions
        // and does not consult the process-wide decimal string digit limit.
        std::string bytes;
        bytes.reserve(value.words.size() * sizeof(std::uint64_t));
        for (auto word : value.words) {
            for (int shift = 0; shift < 64; shift += 8) {
                bytes.push_back(static_cast<char>((word >> shift) & 0xff));
            }
        }
        magnitude = py::int_(0).attr("from_bytes")(py::bytes(bytes), "little");
    }
    if (value.negative) return -magnitude;
    return magnitude;
}

using StringUnits = std::vector<std::uint16_t>;

StringUnits extract_string(v8::Isolate* isolate, v8::Local<v8::String> value) {
    StringUnits units(value->Length());
    if (!units.empty()) value->Write(isolate, 0, value->Length(), units.data());
    return units;
}

py::object string_to_py(const StringUnits& units) {
    if (units.empty()) return py::str("");
    // Specify native byte order explicitly to retain a leading U+FEFF.
    // Combine valid pairs, preserving every unpaired surrogate as a code point.
    int byte_order = std::endian::native == std::endian::little ? -1 : 1;
    auto* text = PyUnicode_DecodeUTF16(reinterpret_cast<const char*>(units.data()),
        static_cast<Py_ssize_t>(units.size() * sizeof(std::uint16_t)), "surrogatepass", &byte_order);
    if (text == nullptr) throw py::error_already_set();
    return py::reinterpret_steal<py::object>(text);
}

// A "plain" data object convertible to dict: an Object that is not any of the
// excluded special/host object kinds.
bool is_plain_object(v8::Local<v8::Value> value) {
    if (!value->IsObject() || value->IsArray()) {
        return false;
    }
    if (value->IsFunction() || value->IsPromise() || value->IsMap() ||
        value->IsSet() || value->IsWeakMap() || value->IsWeakSet() ||
        value->IsDate() || value->IsRegExp() || value->IsProxy() ||
        value->IsArrayBuffer() || value->IsTypedArray() || value->IsDataView() ||
        value->IsSymbolObject() || value->IsBooleanObject() ||
        value->IsNumberObject() || value->IsStringObject() ||
        value->IsBigIntObject() || value->IsExternal() ||
        value->IsNativeError()) {
        return false;
    }
    return true;
}

struct UndefinedValue {};
struct NullValue {};

struct ConvertedNode {
    using ArrayItems = std::vector<ConvertedNode>;
    using ObjectEntries = std::vector<std::pair<StringUnits, ConvertedNode>>;
    using Storage = std::variant<
        UndefinedValue,
        NullValue,
        bool,
        double,
        BigIntWords,
        StringUnits,
        ArrayItems,
        ObjectEntries>;

    Storage value;
};

bool extract_deep_nogil(v8::Isolate* isolate, v8::Local<v8::Context> context,
                        v8::Local<v8::Value> value, int depth,
                        std::vector<v8::Local<v8::Object>>& ancestors,
                        ConvertedNode& out, std::string& err) {
    const auto receiver = value;
    value = unwrap_traced_returned_structure(value);
    if (value->IsUndefined()) {
        out.value = UndefinedValue{};
        return true;
    }
    if (value->IsNull()) {
        out.value = NullValue{};
        return true;
    }
    if (value->IsBoolean()) {
        out.value = value.As<v8::Boolean>()->Value();
        return true;
    }
    if (value->IsBigInt()) {
        out.value = extract_bigint(value.As<v8::BigInt>());
        return true;
    }
    if (value->IsNumber()) {
        out.value = value.As<v8::Number>()->Value();
        return true;
    }
    if (value->IsString()) {
        out.value = extract_string(isolate, value.As<v8::String>());
        return true;
    }

    const bool is_array = value->IsArray();
    const bool is_object = !is_array && is_plain_object(value);
    if (!is_array && !is_object) {
        err = "unsupported JavaScript type for to_py=True: " +
              describe_js_type(value);
        return false;
    }

    if (depth > kMaxConversionDepth) {
        err = "maximum conversion depth (" +
              std::to_string(kMaxConversionDepth) +
              ") exceeded during to_py conversion";
        return false;
    }

    v8::Local<v8::Object> object = value.As<v8::Object>();
    for (const v8::Local<v8::Object>& ancestor : ancestors) {
        if (object->SameValue(ancestor)) {
            err = "circular reference detected during to_py conversion";
            return false;
        }
    }
    ancestors.push_back(object);

    if (is_array) {
        v8::Local<v8::Array> array = value.As<v8::Array>();
        const uint32_t length = array->Length();
        ConvertedNode::ArrayItems items;
        items.reserve(length);
        for (uint32_t index = 0; index < length; ++index) {
            v8::TryCatch try_catch(isolate);
            v8::Local<v8::Value> element;
            if (!array->Get(context, v8::Integer::NewFromUnsigned(isolate, index),
                            receiver.As<v8::Object>()).ToLocal(&element)) {
                ancestors.pop_back();
                err = "property access raised during to_py conversion";
                return false;
            }
            ConvertedNode child;
            if (!extract_deep_nogil(isolate, context, element, depth + 1,
                                    ancestors, child, err)) {
                ancestors.pop_back();
                return false;
            }
            items.push_back(std::move(child));
        }
        out.value = std::move(items);
    } else {
        v8::Local<v8::Array> keys;
        {
            v8::TryCatch try_catch(isolate);
            if (!object->GetOwnPropertyNames(context,
                    static_cast<v8::PropertyFilter>(v8::ONLY_ENUMERABLE | v8::SKIP_SYMBOLS),
                    v8::KeyConversionMode::kConvertToString).ToLocal(&keys)) {
                ancestors.pop_back();
                err = "failed to enumerate object properties";
                return false;
            }
        }
        const uint32_t count = keys->Length();
        ConvertedNode::ObjectEntries entries;
        entries.reserve(count);
        for (uint32_t index = 0; index < count; ++index) {
            v8::Local<v8::Value> key;
            if (!keys->Get(context, index).ToLocal(&key) || !key->IsString()) {
                ancestors.pop_back();
                err = "failed to read object property name";
                return false;
            }
            v8::TryCatch try_catch(isolate);
            v8::Local<v8::Value> property;
            if (!object->Get(context, key, receiver.As<v8::Object>()).ToLocal(&property)) {
                ancestors.pop_back();
                err = "property access raised during to_py conversion";
                return false;
            }
            auto key_string = extract_string(isolate, key.As<v8::String>());
            ConvertedNode child;
            if (!extract_deep_nogil(isolate, context, property, depth + 1,
                                    ancestors, child, err)) {
                ancestors.pop_back();
                return false;
            }
            entries.emplace_back(std::move(key_string), std::move(child));
        }
        out.value = std::move(entries);
    }

    ancestors.pop_back();
    return true;
}

py::object materialize_py_node(const ConvertedNode& node,
                               const py::object& js_undefined_singleton) {
    return std::visit(
        [&](const auto& item) -> py::object {
            using T = std::decay_t<decltype(item)>;
            if constexpr (std::is_same_v<T, UndefinedValue>) {
                return js_undefined_singleton;
            } else if constexpr (std::is_same_v<T, NullValue>) {
                return py::none();
            } else if constexpr (std::is_same_v<T, bool>) {
                return py::bool_(item);
            } else if constexpr (std::is_same_v<T, double>) {
                return convert_number(item);
            } else if constexpr (std::is_same_v<T, BigIntWords>) {
                return bigint_to_py(item);
            } else if constexpr (std::is_same_v<T, StringUnits>) {
                return string_to_py(item);
            } else if constexpr (std::is_same_v<T, ConvertedNode::ArrayItems>) {
                py::list list(item.size());
                for (std::size_t i = 0; i < item.size(); ++i) {
                    list[i] = materialize_py_node(item[i], js_undefined_singleton);
                }
                return list;
            } else {
                py::dict mapping;
                for (const auto& [key, child] : item) {
                    mapping[string_to_py(key)] = materialize_py_node(child, js_undefined_singleton);
                }
                return mapping;
            }
        },
        node.value);
}

}  // namespace

std::string describe_js_type(v8::Local<v8::Value> value) {
    value = unwrap_traced_returned_structure(value);
    if (value->IsArray()) return "Array";
    if (value->IsFunction()) return "Function";
    if (value->IsPromise()) return "Promise";
    if (value->IsMap()) return "Map";
    if (value->IsSet()) return "Set";
    if (value->IsWeakMap()) return "WeakMap";
    if (value->IsWeakSet()) return "WeakSet";
    if (value->IsDate()) return "Date";
    if (value->IsRegExp()) return "RegExp";
    if (value->IsProxy()) return "Proxy";
    if (value->IsArrayBuffer()) return "ArrayBuffer";
    if (value->IsTypedArray()) return "TypedArray";
    if (value->IsDataView()) return "DataView";
    if (value->IsSymbol() || value->IsSymbolObject()) return "Symbol";
    if (value->IsNativeError()) return "Error";
    if (value->IsObject()) return "Object";
    return "object";
}

bool try_convert_primitive(v8::Isolate* isolate, v8::Local<v8::Context> context,
                           v8::Local<v8::Value> value, py::object& out) {
    if (value->IsUndefined()) {
        out = py::module_::import("liv8").attr("JSUndefined");
        return true;
    }
    if (value->IsNull()) {
        out = py::none();
        return true;
    }
    if (value->IsBoolean()) {
        out = py::bool_(value.As<v8::Boolean>()->Value());
        return true;
    }
    if (value->IsBigInt()) {
        BigIntWords words;
        {
            py::gil_scoped_release release_gil;
            words = extract_bigint(value.As<v8::BigInt>());
        }
        out = bigint_to_py(words);
        return true;
    }
    if (value->IsNumber()) {
        out = convert_number(value.As<v8::Number>()->Value());
        return true;
    }
    if (value->IsString()) {
        out = string_to_py(extract_string(isolate, value.As<v8::String>()));
        return true;
    }
    return false;
}

py::object to_python_deep(v8::Isolate* isolate, v8::Local<v8::Context> context,
                          v8::Local<v8::Value> value) {
    py::object primitive;
    if (try_convert_primitive(isolate, context, value, primitive)) {
        return primitive;
    }

    ConvertedNode root;
    std::string err;
    bool ok = false;
    {
        py::gil_scoped_release release_gil;
        auto user_origin = access_user_scope(isolate);
        std::vector<v8::Local<v8::Object>> ancestors;
        ok = extract_deep_nogil(isolate, context, value, 0, ancestors, root, err);
    }

    if (!ok) {
        throw ConversionError(std::move(err));
    }

    py::object js_undefined_singleton =
        py::module_::import("liv8").attr("JSUndefined");
    return materialize_py_node(root, js_undefined_singleton);
}

}  // namespace iv8
