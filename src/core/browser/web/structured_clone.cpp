#include "structured_clone.h"

#include <cstring>
#include <deque>

#include "iv8/access_summary.h"
#include "iv8/access_origin.h"
#include "iv8/query_parameters.h"
#include "iv8/url_parser.h"
#include "../internal/trace_hooks.h"
#include "../window/history_state.h"
#include "../window/window_trace_support.h"

namespace iv8::browser {
namespace {

// A frame holds the snapshot of keys (or Map/Set entries) for one open
// container. A deque keeps references stable while a child is being added.
struct CloneFrame {
    int depth;
    v8::Local<v8::Object> source;
    v8::Local<v8::Object> receiver;
    v8::Local<v8::Object> clone;
    v8::Local<v8::Array> items;
    std::uint32_t index = 0;
    v8::Local<v8::Value> map_key;
};

bool own_data_value(v8::Isolate* isolate, v8::Local<v8::Context> context,
                    v8::Local<v8::Object> source,
                    v8::Local<v8::String> key, v8::Local<v8::Value>* result) {
    v8::Local<v8::Value> descriptor;
    if (!source->GetOwnPropertyDescriptor(context, key).ToLocal(&descriptor)) return false;
    if (!descriptor->IsObject()) return true;
    auto object = descriptor.As<v8::Object>();
    auto field = v8::String::NewFromUtf8Literal(isolate, "value");
    auto has_value = object->HasOwnProperty(context, field);
    if (has_value.IsNothing()) return false;
    return !has_value.FromJust() || object->Get(context, field).ToLocal(result);
}

// V8 serializes only an own data cause. Preserve the native Error fields on
// a separate shell so a shared or cyclic cause can use the same identity map.
v8::MaybeLocal<v8::Object> history_error_shell(v8::Isolate* isolate,
    v8::Local<v8::Context> context, v8::Local<v8::Object> source) {
    auto name_key = v8::String::NewFromUtf8Literal(isolate, "name");
    auto message_key = v8::String::NewFromUtf8Literal(isolate, "message");
    auto stack_key = v8::String::NewFromUtf8Literal(isolate, "stack");
    v8::Local<v8::Value> name, message, stack;
    if (!own_data_value(isolate, context, source, message_key, &message) ||
        !source->Get(context, name_key).ToLocal(&name) ||
        !source->Get(context, stack_key).ToLocal(&stack)) return {};
    auto shell = v8::Exception::Error(v8::String::Empty(isolate)).As<v8::Object>();
    if (!shell->CreateDataProperty(context, name_key, name).FromMaybe(false) ||
        !shell->CreateDataProperty(context, stack_key, stack).FromMaybe(false)) return {};
    if (message.IsEmpty()) {
        if (!shell->Delete(context, message_key).FromMaybe(false)) return {};
    } else if (!shell->CreateDataProperty(context, message_key, message).FromMaybe(false)) {
        return {};
    }
    return shell;
}

v8::MaybeLocal<v8::Value> clone_node(
    v8::Isolate* isolate, v8::Local<v8::Context> context,
    v8::Local<v8::Value> value, v8::Local<v8::Map> seen, int depth,
    bool* out_data_clone_error, const std::string* history_operation,
    std::deque<CloneFrame>& pending) {
    // History uses the native serializer's own nesting checks. Bound even a
    // non-terminating getter chain before it can allocate unbounded frames.
    if (depth > (history_operation ? 8192 : 512)) {
        isolate->ThrowException(v8::Exception::RangeError(
            history_operation
                ? v8::String::NewFromUtf8Literal(isolate, "Maximum call stack size exceeded")
                : v8::String::NewFromUtf8Literal(isolate, "structuredClone: nesting is too deep")));
        return {};
    }
    const auto receiver = value;
    value = unwrap_traced_returned_structure(value);
    if (value->IsObject()) {
        v8::Local<v8::Value> existing;
        if (!seen->Get(context, value).ToLocal(&existing)) return {};
        if (!existing->IsUndefined()) return existing;
    }
    if (history_operation != nullptr) {
        // Leave History's native leaf types to V8. Invalid leaves must fail
        // before the next getter runs, just as in the direct prod serializer.
        if (!value->IsObject() && !value->IsSymbol()) return value;
        if (value->IsNativeError()) {
            auto source = value.As<v8::Object>();
            v8::Local<v8::Value> cause;
            if (!own_data_value(isolate, context, source,
                    v8::String::NewFromUtf8Literal(isolate, "cause"), &cause)) return {};
            v8::Local<v8::Object> shell;
            if (!history_error_shell(isolate, context, source).ToLocal(&shell) ||
                seen->Set(context, value, shell).IsEmpty()) return {};
            if (!cause.IsEmpty()) {
                auto items = v8::Array::New(isolate, &cause, 1);
                pending.push_back({depth, source, source, shell, items});
            }
            return shell;
        }
        if (!value->IsArray() && !value->IsMap() && !value->IsSet()) {
            v8::Local<v8::ArrayBuffer> copied_buffer;
            if (value->IsArrayBufferView()) {
                auto buffer = value.As<v8::ArrayBufferView>()->Buffer();
                v8::Local<v8::Value> copy;
                if (!clone_node(isolate, context, buffer, seen, depth + 1, nullptr,
                                history_operation, pending).ToLocal(&copy) ||
                    !copy->IsArrayBuffer()) return {};
                copied_buffer = copy.As<v8::ArrayBuffer>();
            }
            v8::Local<v8::Value> leaf;
            if (!prepare_history_leaf(isolate, context, value, *history_operation,
                                      copied_buffer).ToLocal(&leaf)) return {};
            if (!leaf->IsUndefined()) {
                if (seen->Set(context, value, leaf).IsEmpty()) return {};
                return leaf;
            }
        }
    } else if (value->IsSymbol() || value->IsSymbolObject() ||
        value->IsFunction() || value->IsPromise() || value->IsWeakMap() ||
        value->IsWeakSet() || value->IsRegExp() || value->IsNativeError() ||
        value->IsSharedArrayBuffer() || value->IsProxy()) {
        if (out_data_clone_error != nullptr) *out_data_clone_error = true;
        isolate->ThrowException(v8::Exception::TypeError(
            v8::String::NewFromUtf8Literal(
                isolate, "structuredClone: value cannot be cloned")));
        return {};
    }
    if (!value->IsObject()) {
        return value;  // primitives (including BigInt) are returned as-is
    }
    if (value->SameValue(context->Global())) {
        if (out_data_clone_error != nullptr) *out_data_clone_error = true;
        isolate->ThrowException(v8::Exception::TypeError(
            v8::String::NewFromUtf8Literal(
                isolate, "structuredClone: the global object cannot be cloned")));
        return {};
    }
    if (host_object_backing(value) != nullptr) {
        if (out_data_clone_error != nullptr) *out_data_clone_error = true;
        isolate->ThrowException(v8::Exception::TypeError(
            v8::String::NewFromUtf8Literal(
                isolate, "structuredClone: host objects cannot be cloned")));
        return {};
    }
    const auto remember = [&](v8::Local<v8::Value> clone) {
        if (seen->Set(context, value, clone).IsEmpty()) {
            return false;
        }
        return true;
    };

    if (value->IsDate()) {
        v8::Local<v8::Value> clone;
        if (!v8::Date::New(context, value.As<v8::Date>()->ValueOf())
                 .ToLocal(&clone)) {
            return {};
        }
        if (!remember(clone)) {
            return {};
        }
        return clone;
    }
    if (value->IsBooleanObject()) {
        v8::Local<v8::Value> clone = v8::BooleanObject::New(
            isolate, value.As<v8::BooleanObject>()->ValueOf());
        if (!remember(clone)) {
            return {};
        }
        return clone;
    }
    if (value->IsNumberObject()) {
        v8::Local<v8::Value> clone = v8::NumberObject::New(
            isolate, value.As<v8::NumberObject>()->ValueOf());
        if (!remember(clone)) {
            return {};
        }
        return clone;
    }
    if (value->IsStringObject()) {
        v8::Local<v8::Value> clone = v8::StringObject::New(
            isolate, value.As<v8::StringObject>()->ValueOf());
        if (!remember(clone)) {
            return {};
        }
        return clone;
    }
    if (value->IsBigIntObject()) {
        // v8::BigIntObject::New only accepts int64_t; boxing the original
        // primitive preserves the full BigInt value.
        v8::Local<v8::Value> primitive =
            value.As<v8::BigIntObject>()->ValueOf();
        v8::Local<v8::Object> clone;
        if (!primitive->ToObject(context).ToLocal(&clone)) {
            return {};
        }
        if (!remember(clone)) {
            return {};
        }
        return clone;
    }
    if (value->IsArrayBuffer()) {
        v8::Local<v8::ArrayBuffer> source = value.As<v8::ArrayBuffer>();
        if (source->WasDetached()) {
            if (out_data_clone_error != nullptr) *out_data_clone_error = true;
            isolate->ThrowException(v8::Exception::TypeError(
                v8::String::NewFromUtf8Literal(
                    isolate, "structuredClone: detached buffer")));
            return {};
        }
        const std::size_t length = source->ByteLength();
        v8::Local<v8::ArrayBuffer> clone = v8::ArrayBuffer::New(isolate, length);
        if (length > 0) {
            std::memcpy(clone->Data(), source->Data(), length);
        }
        if (!remember(clone)) {
            return {};
        }
        return clone;
    }
    if (value->IsTypedArray() || value->IsDataView()) {
        v8::Local<v8::ArrayBufferView> view = value.As<v8::ArrayBufferView>();
        // Clone the whole backing buffer through `seen` so multiple views (and
        // a direct reference to the buffer) share one cloned buffer, and keep
        // the original byte offset/length of the view.
        v8::Local<v8::Value> buffer_value;
        if (!clone_node(isolate, context, view->Buffer(), seen, depth + 1,
                        out_data_clone_error, history_operation, pending).ToLocal(&buffer_value)) {
            return {};
        }
        v8::Local<v8::ArrayBuffer> buffer = buffer_value.As<v8::ArrayBuffer>();
        const std::size_t byte_offset = view->ByteOffset();
        const std::size_t byte_length = view->ByteLength();
        v8::Local<v8::Value> clone;
        if (value->IsDataView()) {
            clone = v8::DataView::New(buffer, byte_offset, byte_length);
        } else {
            v8::Local<v8::TypedArray> typed = value.As<v8::TypedArray>();
            const std::size_t count = typed->Length();
            if (value->IsUint8Array()) {
                clone = v8::Uint8Array::New(buffer, byte_offset, count);
            } else if (value->IsUint8ClampedArray()) {
                clone = v8::Uint8ClampedArray::New(buffer, byte_offset, count);
            } else if (value->IsInt8Array()) {
                clone = v8::Int8Array::New(buffer, byte_offset, count);
            } else if (value->IsUint16Array()) {
                clone = v8::Uint16Array::New(buffer, byte_offset, count);
            } else if (value->IsInt16Array()) {
                clone = v8::Int16Array::New(buffer, byte_offset, count);
            } else if (value->IsUint32Array()) {
                clone = v8::Uint32Array::New(buffer, byte_offset, count);
            } else if (value->IsInt32Array()) {
                clone = v8::Int32Array::New(buffer, byte_offset, count);
            } else if (value->IsFloat16Array()) {
                clone = v8::Float16Array::New(buffer, byte_offset, count);
            } else if (value->IsFloat32Array()) {
                clone = v8::Float32Array::New(buffer, byte_offset, count);
            } else if (value->IsFloat64Array()) {
                clone = v8::Float64Array::New(buffer, byte_offset, count);
            } else if (value->IsBigInt64Array()) {
                clone = v8::BigInt64Array::New(buffer, byte_offset, count);
            } else if (value->IsBigUint64Array()) {
                clone = v8::BigUint64Array::New(buffer, byte_offset, count);
            } else {
                if (out_data_clone_error != nullptr) *out_data_clone_error = true;
                isolate->ThrowException(v8::Exception::TypeError(
                    v8::String::NewFromUtf8Literal(
                        isolate, "structuredClone: unsupported typed array")));
                return {};
            }
        }
        if (!remember(clone)) {
            return {};
        }
        return clone;
    }
    auto source = value.As<v8::Object>();
    v8::Local<v8::Object> clone;
    v8::Local<v8::Array> items;
    if (value->IsMap()) {
        clone = v8::Map::New(isolate);
        items = value.As<v8::Map>()->AsArray();
    } else if (value->IsSet()) {
        clone = v8::Set::New(isolate);
        items = value.As<v8::Set>()->AsArray();
    } else {
        if (value->IsArray()) {
            clone = v8::Array::New(isolate);
            // Preserve sparse arrays beyond the signed int range.
            if (!clone->Set(context, v8::String::NewFromUtf8Literal(isolate, "length"),
                    v8::Integer::NewFromUnsigned(isolate, value.As<v8::Array>()->Length()))
                     .FromMaybe(false)) return {};
        } else {
            clone = v8::Object::New(isolate);
        }
        if (!access_user_operation(isolate, [&] {
                return source->GetOwnPropertyNames(context,
                    static_cast<v8::PropertyFilter>(v8::ONLY_ENUMERABLE | v8::SKIP_SYMBOLS),
                    v8::KeyConversionMode::kConvertToString);
            }).ToLocal(&items)) return {};
    }
    if (!remember(clone)) return {};
    pending.push_back({depth, source, receiver.As<v8::Object>(), clone, items});
    return clone;
}

// Walk children in serialization order. Allocate and remember each container
// before its first child, including a Map key that refers back to the Map.
v8::MaybeLocal<v8::Value> clone_graph(
    v8::Isolate* isolate, v8::Local<v8::Context> context,
    v8::Local<v8::Value> value, v8::Local<v8::Map> seen, int depth,
    bool* out_data_clone_error, const std::string* history_operation) {
    std::deque<CloneFrame> pending;
    v8::Local<v8::Value> root;
    if (!clone_node(isolate, context, value, seen, depth, out_data_clone_error,
                    history_operation, pending).ToLocal(&root)) return {};
    while (!pending.empty()) {
        auto& frame = pending.back();
        if (frame.index == frame.items->Length()) {
            pending.pop_back();
            continue;
        }
        v8::Local<v8::Value> item;
        if (!frame.items->Get(context, frame.index++).ToLocal(&item)) return {};
        v8::Local<v8::String> name;
        if (frame.clone->IsNativeError()) {
            name = v8::String::NewFromUtf8Literal(isolate, "cause");
        } else if (!frame.clone->IsMap() && !frame.clone->IsSet()) {
            name = item.As<v8::String>();
            // A preceding getter can delete a later key. Never copy an
            // inherited replacement or expose a private proxy target as this.
            auto own = frame.source->HasOwnProperty(context, name);
            if (own.IsNothing()) return {};
            if (!own.FromJust()) continue;
            if (!access_user_operation(isolate, [&] {
                    return frame.source->Get(context, name, frame.receiver);
                }).ToLocal(&item)) return {};
        }
        v8::Local<v8::Value> child;
        if (!clone_node(isolate, context, item, seen, frame.depth + 1,
                        out_data_clone_error, history_operation, pending).ToLocal(&child)) return {};
        if (frame.clone->IsMap()) {
            if (frame.index % 2 == 1) {
                frame.map_key = child;
            } else if (frame.clone.As<v8::Map>()->Set(context, frame.map_key, child).IsEmpty()) {
                return {};
            }
        } else if (frame.clone->IsSet()) {
            if (frame.clone.As<v8::Set>()->Add(context, child).IsEmpty()) return {};
        } else if (!frame.clone->CreateDataProperty(context, name, child).FromMaybe(false)) {
            return {};
        }
    }
    return root;
}

}  // namespace

v8::MaybeLocal<v8::Value> structured_clone_value(
    v8::Isolate* isolate, v8::Local<v8::Context> context,
    v8::Local<v8::Value> value, v8::Local<v8::Map> seen, int depth,
    bool* out_data_clone_error) {
    return clone_graph(isolate, context, value, seen, depth, out_data_clone_error, nullptr);
}

v8::MaybeLocal<v8::Value> prepare_history_state(v8::Isolate* isolate,
    v8::Local<v8::Context> context, v8::Local<v8::Value> value,
    const std::string& operation) {
    return clone_graph(isolate, context, value, v8::Map::New(isolate), 0, nullptr, &operation);
}

void structured_clone_callback(
    const v8::FunctionCallbackInfo<v8::Value>& info) {
    v8::Isolate* isolate = info.GetIsolate();
    const auto sequence = window_trace_record(isolate, "structuredClone", AccessOperation::kCall);
    AccessCallCompletion completion(isolate, sequence, info);
    watch_record(isolate, "window", "structuredClone");
    v8::Local<v8::Context> context = isolate->GetCurrentContext();
    if (info.Length() < 1) {
        isolate->ThrowException(v8::Exception::TypeError(
            v8::String::NewFromUtf8Literal(
                isolate, "structuredClone: value is required")));
        return;
    }
    v8::Local<v8::Map> seen = v8::Map::New(isolate);
    v8::Local<v8::Value> clone;
    if (!structured_clone_value(isolate, context, info[0], seen, 0)
             .ToLocal(&clone)) {
        return;
    }
    info.GetReturnValue().Set(clone);
}

}  // namespace iv8::browser
