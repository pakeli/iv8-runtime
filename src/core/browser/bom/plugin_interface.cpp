#include "plugin_interface.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <initializer_list>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "iv8/access_origin.h"
#include "iv8/access_summary.h"
#include "iv8/host_object.h"
#include "iv8/page_state.h"
#include "iv8/web_interface.h"
#include "../internal/common.h"
#include "../internal/trace_hooks.h"
#include "../internal/web_idl_primitive.h"
#include "../window/window_trace_support.h"

namespace iv8::browser {
namespace {

constexpr std::array<std::string_view, 5> kPluginNames = {
    "PDF Viewer", "Chrome PDF Viewer", "Chromium PDF Viewer",
    "Microsoft Edge PDF Viewer", "WebKit built-in PDF",
};
constexpr std::array<std::string_view, 2> kMimeNames = {"application/pdf", "text/pdf"};
enum class PluginKind { kPluginArray, kPlugin, kMimeTypeArray, kMimeType };

class PluginHost;
void configure_collection(v8::Local<v8::ObjectTemplate> object_template);

class PluginHost final : public HostObject {
public:
    PluginHost(PluginKind kind, PageState* owner = nullptr, std::size_t index = 0)
        : kind_(kind), owner_(owner), index_(index) {}

    std::string global_name() const override { return {}; }
    std::string prototype_key() const override {
        switch (kind_) {
            case PluginKind::kPluginArray: return "PluginArray";
            case PluginKind::kPlugin: return "Plugin";
            case PluginKind::kMimeTypeArray: return "MimeTypeArray";
            case PluginKind::kMimeType: return "MimeType";
        }
        return {};
    }
    std::string trace_label() const override { return prototype_key(); }
    std::string trace_object_type() const override {
        switch (kind_) {
            case PluginKind::kPluginArray: return "plugin_array";
            case PluginKind::kPlugin: return "plugin";
            case PluginKind::kMimeTypeArray: return "mime_type_array";
            case PluginKind::kMimeType: return "mime_type";
        }
        return {};
    }
    std::vector<std::string> property_names() const override {
        if (kind_ == PluginKind::kPlugin) return {"name", "filename", "description", "length"};
        if (kind_ == PluginKind::kMimeType) return {"type", "suffixes", "description", "enabledPlugin"};
        return {"length"};
    }
    std::vector<std::string> method_names() const override {
        if (kind_ == PluginKind::kMimeType) return {};
        if (kind_ == PluginKind::kPluginArray) return {"item", "namedItem", "refresh"};
        return {"item", "namedItem"};
    }
    bool configure_object_template(v8::Isolate*,
                                   v8::Local<v8::ObjectTemplate> object_template) override {
        // MimeType is an ordinary extensible platform object. It must remain
        // free of interceptors so preventExtensions/freeze can succeed.
        if (kind_ != PluginKind::kMimeType) configure_collection(object_template);
        return true;
    }
    void set_wrapper(v8::Isolate* isolate, v8::Local<v8::Object> wrapper) {
        wrapper_.Reset(isolate, wrapper);
    }
    void set_enabled_plugin(v8::Isolate* isolate, v8::Local<v8::Object> plugin) {
        enabled_plugin_.Reset(isolate, plugin);
    }
    void append(v8::Isolate* isolate, v8::Local<v8::Object> entry) {
        entries_.emplace_back(isolate, entry);
    }
    std::size_t size() const {
        return kind_ == PluginKind::kPlugin ? kMimeNames.size() : entries_.size();
    }
    std::string entry_name(std::size_t index) const {
        return std::string(kind_ == PluginKind::kPluginArray ? kPluginNames[index] : kMimeNames[index]);
    }
    int named_index(std::string_view name) const {
        for (std::size_t index = 0; index < size(); ++index) {
            if (name == entry_name(index)) return static_cast<int>(index);
        }
        return -1;
    }
    v8::Local<v8::Value> entry(v8::Isolate* isolate,
                              v8::Local<v8::Context> context, std::size_t index) {
        if (index >= size()) return v8::Null(isolate);
        if (kind_ != PluginKind::kPlugin) return entries_[index].Get(isolate);
        // Chrome creates a fresh MIME wrapper for each Plugin lookup. Its
        // enabledPlugin edge retains the containing Plugin, not this wrapper.
        auto mime = std::make_unique<PluginHost>(PluginKind::kMimeType, owner_, index);
        mime->set_enabled_plugin(isolate, wrapper_.Get(isolate));
        return owner_->adopt_ephemeral_host_object(isolate, context, std::move(mime));
    }
    v8::Local<v8::Value> get_property(v8::Isolate* isolate,
        v8::Local<v8::Context>, const std::string& name) override {
        if (name == "length") return v8::Integer::NewFromUnsigned(isolate, static_cast<std::uint32_t>(size()));
        if (kind_ == PluginKind::kPlugin) {
            if (name == "name") return v8_string(isolate, std::string(kPluginNames[index_]));
            if (name == "filename") return v8::String::NewFromUtf8Literal(isolate, "internal-pdf-viewer");
        }
        if (kind_ == PluginKind::kMimeType) {
            if (name == "type") return v8_string(isolate, std::string(kMimeNames[index_]));
            if (name == "suffixes") return v8::String::NewFromUtf8Literal(isolate, "pdf");
            if (name == "enabledPlugin") return enabled_plugin_.IsEmpty()
                ? v8::Local<v8::Value>(v8::Null(isolate)) : enabled_plugin_.Get(isolate);
        }
        if (name == "description") return v8::String::NewFromUtf8Literal(isolate, "Portable Document Format");
        return v8::Undefined(isolate);
    }
    v8::Local<v8::Value> call_method(v8::Isolate* isolate,
        v8::Local<v8::Context> context, const std::string& name,
        const v8::FunctionCallbackInfo<v8::Value>& arguments) override {
        watch_record(isolate, trace_label(), name);
        if (name == "refresh") {
            // The configured metadata is fixed; no plugin installation or
            // browser navigation is performed by this offline collection.
            if (arguments.Length() > 0 && arguments[0]->BooleanValue(isolate)) {
                owner_->record_navigation(isolate, "reload", owner_->current_url());
            }
            return v8::Undefined(isolate);
        }
        if (name != "item" && name != "namedItem") return v8::Undefined(isolate);
        const auto prefix = "Failed to execute '" + name + "' on '" + prototype_key() + "': ";
        const auto fail = [&](const std::string& message) {
            isolate->ThrowException(v8::Exception::TypeError(v8_string(isolate, prefix + message).As<v8::String>()));
        };
        if (arguments.Length() == 0) {
            fail("1 argument required, but only 0 present.");
            return v8::Undefined(isolate);
        }
        if (name == "namedItem") {
            std::string key;
            if (!web_idl_dom_string(isolate, context, arguments[0], prefix, &key)) return v8::Undefined(isolate);
            const auto index = named_index(key);
            return index < 0 ? v8::Local<v8::Value>(v8::Null(isolate)) : entry(isolate, context, index);
        }
        v8::Local<v8::Value> primitive;
        if (!web_idl_to_primitive(isolate, context, arguments[0], false, prefix, &primitive)) return v8::Undefined(isolate);
        if (primitive->IsBigInt() || primitive->IsSymbol()) {
            fail(primitive->IsBigInt() ? "Cannot convert a BigInt value to a number" : "Cannot convert a Symbol value to a number");
            return v8::Undefined(isolate);
        }
        const auto index = primitive->Uint32Value(context);
        return index.IsNothing() ? v8::Local<v8::Value>(v8::Undefined(isolate)) : entry(isolate, context, index.FromJust());
    }
    void release_v8_handles() noexcept override {
        for (auto& entry : entries_) entry.Reset();
        entries_.clear();
        enabled_plugin_.Reset();
        wrapper_.Reset();
    }

private:
    PluginKind kind_;
    PageState* owner_;
    std::size_t index_;
    std::vector<v8::Global<v8::Object>> entries_;
    v8::Global<v8::Object> enabled_plugin_;
    v8::Global<v8::Object> wrapper_;
};

PluginHost* collection(v8::Local<v8::Object> object) {
    auto* host = host_object_backing(object);
    if (host == nullptr) return nullptr;
    const auto key = host->prototype_key();
    if (key != "PluginArray" && key != "Plugin" && key != "MimeTypeArray") return nullptr;
    return static_cast<PluginHost*>(host);
}

int visible_name(v8::Isolate* isolate, v8::Local<v8::Context> context,
    v8::Local<v8::Object> holder, PluginHost* host, v8::Local<v8::Name> key, std::string& name) {
    if (host == nullptr || !key->IsString()) return -1;
    v8::String::Utf8Value text(isolate, key);
    if (*text == nullptr) return -1;
    name.assign(*text, text.length());
    const auto index = host->named_index(name);
    if (index < 0) return -1;
    const auto own = holder->HasRealNamedProperty(context, key);
    if (own.IsNothing()) return -2;
    if (own.FromJust()) return -1;
    auto prototype = holder->GetPrototype();
    for (int depth = 0; depth < 1000 && prototype->IsObject(); ++depth) {
        // Legacy named-property visibility uses real prototype metadata. A
        // Proxy prototype hides the named entry without running its has trap.
        if (prototype->IsProxy()) return -1;
        auto object = prototype.As<v8::Object>();
        const auto present = object->HasRealNamedProperty(context, key);
        if (present.IsNothing()) return -2;
        if (present.FromJust()) return -1;
        prototype = object->GetPrototype();
        if (depth == 999 && prototype->IsObject()) return -1;
    }
    return index;
}

void trace_get(v8::Isolate* isolate, PluginHost* host, const std::string& name,
               v8::Local<v8::Value> value) {
    auto* trace = access_trace_from_isolate(isolate);
    if (trace == nullptr || !trace->enabled() || value.IsEmpty()) return;
    const auto sequence = trace->record(host, host->trace_object_type(), host->trace_label(), name, AccessOperation::kGet);
    if (sequence == 0) return;
    try {
        AccessCompletion completion;
        completion.outcome = "returned";
        completion.value_summary = access_value_summary(isolate, value);
        completion.value_type = access_host_type(value);
        trace->complete(sequence, std::move(completion));
    } catch (...) {}
}

void trace_has(v8::Isolate* isolate, PluginHost* host, const std::string& name, bool present) {
    auto* trace = access_trace_from_isolate(isolate);
    if (trace == nullptr || !trace->enabled() || host == nullptr) return;
    const auto sequence = trace->record(host, host->trace_object_type(), host->trace_label(), name, AccessOperation::kHas);
    if (sequence == 0) return;
    try {
        AccessCompletion completion;
        completion.outcome = "returned";
        completion.return_summary = present ? "boolean:true" : "boolean:false";
        trace->complete(sequence, std::move(completion));
    } catch (...) {}
}

bool real_named_on_chain(v8::Isolate* isolate, v8::Local<v8::Context> context,
                         v8::Local<v8::Object> holder, v8::Local<v8::Name> key) {
    auto runtime_origin = access_runtime_scope(isolate);
    v8::Local<v8::Value> current = holder;
    for (int depth = 0; depth < 1000 && current->IsObject(); ++depth) {
        if (current->IsProxy()) return true;
        auto object = current.As<v8::Object>();
        if (object->HasRealNamedProperty(context, key).FromMaybe(false)) return true;
        current = object->GetPrototype();
    }
    return false;
}

bool real_indexed_on_chain(v8::Isolate* isolate, v8::Local<v8::Context> context,
                           v8::Local<v8::Object> holder, std::uint32_t index) {
    auto runtime_origin = access_runtime_scope(isolate);
    v8::Local<v8::Value> current = holder;
    for (int depth = 0; depth < 1000 && current->IsObject(); ++depth) {
        if (current->IsProxy()) return true;
        auto object = current.As<v8::Object>();
        if (object->HasRealIndexedProperty(context, index).FromMaybe(false)) return true;
        current = object->GetPrototype();
    }
    return false;
}

v8::Local<v8::Object> entry_descriptor(v8::Isolate* isolate,
    v8::Local<v8::Context> context, v8::Local<v8::Value> value, bool enumerable) {
    auto descriptor = v8::Object::New(isolate);
    if (!descriptor->CreateDataProperty(context, v8::String::NewFromUtf8Literal(isolate, "value"), value).FromMaybe(false) ||
        !descriptor->CreateDataProperty(context, v8::String::NewFromUtf8Literal(isolate, "writable"), v8::False(isolate)).FromMaybe(false) ||
        !descriptor->CreateDataProperty(context, v8::String::NewFromUtf8Literal(isolate, "enumerable"), v8::Boolean::New(isolate, enumerable)).FromMaybe(false) ||
        !descriptor->CreateDataProperty(context, v8::String::NewFromUtf8Literal(isolate, "configurable"), v8::True(isolate)).FromMaybe(false)) return {};
    return descriptor;
}

v8::Intercepted indexed_get(std::uint32_t index, const v8::PropertyCallbackInfo<v8::Value>& info) {
    auto* host = collection(info.Holder());
    if (host == nullptr || index >= host->size()) return v8::Intercepted::kNo;
    auto value = host->entry(info.GetIsolate(), info.GetIsolate()->GetCurrentContext(), index);
    if (!value.IsEmpty()) {
        trace_get(info.GetIsolate(), host, std::to_string(index), value);
        info.GetReturnValue().Set(value);
    }
    return v8::Intercepted::kYes;
}

v8::Intercepted indexed_set(std::uint32_t index, v8::Local<v8::Value> value,
    const v8::PropertyCallbackInfo<v8::Boolean>& info) {
    if (auto* trace = access_trace_from_isolate(info.GetIsolate()); trace && trace->enabled()) {
        trace_read_only_write(info.GetIsolate(), info.Holder(),
            v8_string(info.GetIsolate(), std::to_string(index)).As<v8::String>(), value, true);
    }
    info.GetReturnValue().Set(true);
    return v8::Intercepted::kYes;
}
v8::Intercepted indexed_define(std::uint32_t, const v8::PropertyDescriptor&, const v8::PropertyCallbackInfo<v8::Boolean>& info) {
    info.GetReturnValue().Set(true);
    return v8::Intercepted::kYes;
}
v8::Intercepted indexed_query(std::uint32_t index, const v8::PropertyCallbackInfo<v8::Integer>& info) {
    auto* host = collection(info.Holder());
    auto* isolate = info.GetIsolate();
    if (host == nullptr || index >= host->size()) {
        if (host != nullptr) {
            const bool present = real_indexed_on_chain(isolate, isolate->GetCurrentContext(), info.Holder(), index);
            trace_has(isolate, host, std::to_string(index), present);
        }
        return v8::Intercepted::kNo;
    }
    trace_has(isolate, host, std::to_string(index), true);
    // V8 uses query attributes when assigning through another receiver.
    // Allow that ordinary receiver write; own descriptors remain readonly
    // through indexed_descriptor and direct writes use the inert setter.
    info.GetReturnValue().Set(static_cast<int>(v8::None));
    return v8::Intercepted::kYes;
}
v8::Intercepted indexed_delete(std::uint32_t index, const v8::PropertyCallbackInfo<v8::Boolean>& info) {
    auto* host = collection(info.Holder());
    info.GetReturnValue().Set(host == nullptr || index >= host->size());
    return v8::Intercepted::kYes;
}
void indexed_enumerate(const v8::PropertyCallbackInfo<v8::Array>& info) {
    auto* host = collection(info.Holder());
    const auto length = host == nullptr ? 0U : static_cast<std::uint32_t>(host->size());
    auto result = v8::Array::New(info.GetIsolate(), length);
    for (std::uint32_t index = 0; index < length; ++index) {
        if (!result->CreateDataProperty(info.GetIsolate()->GetCurrentContext(), index,
                v8::Integer::NewFromUnsigned(info.GetIsolate(), index)).FromMaybe(false)) return;
    }
    info.GetReturnValue().Set(result);
}
v8::Intercepted indexed_descriptor(std::uint32_t index, const v8::PropertyCallbackInfo<v8::Value>& info) {
    auto* host = collection(info.Holder());
    if (host == nullptr || index >= host->size()) return v8::Intercepted::kNo;
    auto context = info.GetIsolate()->GetCurrentContext();
    auto value = host->entry(info.GetIsolate(), context, index);
    if (!value.IsEmpty()) {
        auto descriptor = entry_descriptor(info.GetIsolate(), context, value, true);
        if (!descriptor.IsEmpty()) info.GetReturnValue().Set(descriptor);
    }
    return v8::Intercepted::kYes;
}

v8::Intercepted named_get(v8::Local<v8::Name> key, const v8::PropertyCallbackInfo<v8::Value>& info) {
    if (key->IsSymbol()) {
        trace_symbol_lookup(info.GetIsolate(), info.Holder(), key, AccessOperation::kGetProbe);
        return v8::Intercepted::kNo;
    }
    auto* host = collection(info.Holder());
    std::string name;
    const auto index = visible_name(info.GetIsolate(), info.GetIsolate()->GetCurrentContext(), info.Holder(), host, key, name);
    if (index == -2) return v8::Intercepted::kYes;
    if (index < 0) return v8::Intercepted::kNo;
    auto value = host->entry(info.GetIsolate(), info.GetIsolate()->GetCurrentContext(), index);
    if (!value.IsEmpty()) {
        trace_get(info.GetIsolate(), host, name, value);
        info.GetReturnValue().Set(value);
    }
    return v8::Intercepted::kYes;
}
v8::Intercepted named_set(v8::Local<v8::Name> key, v8::Local<v8::Value> value, const v8::PropertyCallbackInfo<v8::Boolean>& info) {
    std::string name;
    const auto index = visible_name(info.GetIsolate(), info.GetIsolate()->GetCurrentContext(), info.Holder(), collection(info.Holder()), key, name);
    if (index == -2) return v8::Intercepted::kYes;
    trace_read_only_write(info.GetIsolate(), info.Holder(), key, value, index >= 0);
    if (index < 0) return v8::Intercepted::kNo;
    info.GetReturnValue().Set(true);
    return v8::Intercepted::kYes;
}
v8::Intercepted named_define(v8::Local<v8::Name> key, const v8::PropertyDescriptor&, const v8::PropertyCallbackInfo<v8::Boolean>& info) {
    std::string name;
    const auto index = visible_name(info.GetIsolate(), info.GetIsolate()->GetCurrentContext(), info.Holder(), collection(info.Holder()), key, name);
    if (index == -2) return v8::Intercepted::kYes;
    if (index < 0) return v8::Intercepted::kNo;
    info.GetReturnValue().Set(true);
    return v8::Intercepted::kYes;
}
v8::Intercepted named_query(v8::Local<v8::Name> key, const v8::PropertyCallbackInfo<v8::Integer>& info) {
    if (key->IsSymbol()) {
        trace_symbol_lookup(info.GetIsolate(), info.Holder(), key, AccessOperation::kHas);
        return v8::Intercepted::kNo;
    }
    auto* isolate = info.GetIsolate();
    auto context = isolate->GetCurrentContext();
    auto* host = collection(info.Holder());
    std::string name;
    const auto index = visible_name(isolate, context, info.Holder(), host, key, name);
    if (index == -2) return v8::Intercepted::kYes;
    if (index < 0) {
        if (host != nullptr && !key.IsEmpty() && key->IsString()) {
            v8::String::Utf8Value utf8(isolate, key);
            if (*utf8 != nullptr) {
                const bool present = real_named_on_chain(isolate, context, info.Holder(), key);
                trace_has(isolate, host, std::string(*utf8, static_cast<std::size_t>(utf8.length())), present);
            }
        }
        return v8::Intercepted::kNo;
    }
    trace_has(isolate, host, name, true);
    info.GetReturnValue().Set(static_cast<int>(v8::ReadOnly | v8::DontEnum));
    return v8::Intercepted::kYes;
}
v8::Intercepted named_delete(v8::Local<v8::Name> key, const v8::PropertyCallbackInfo<v8::Boolean>& info) {
    std::string name;
    const auto index = visible_name(info.GetIsolate(), info.GetIsolate()->GetCurrentContext(), info.Holder(), collection(info.Holder()), key, name);
    if (index == -2) return v8::Intercepted::kYes;
    if (index < 0) return v8::Intercepted::kNo;
    info.GetReturnValue().Set(false);
    return v8::Intercepted::kYes;
}
void named_enumerate(const v8::PropertyCallbackInfo<v8::Array>& info) {
    auto* host = collection(info.Holder());
    const auto length = host == nullptr ? 0U : static_cast<std::uint32_t>(host->size());
    auto result = v8::Array::New(info.GetIsolate(), length);
    for (std::uint32_t index = 0; index < length; ++index) {
        if (!result->CreateDataProperty(info.GetIsolate()->GetCurrentContext(), index,
                v8_string(info.GetIsolate(), host->entry_name(index))).FromMaybe(false)) return;
    }
    info.GetReturnValue().Set(result);
}
v8::Intercepted named_descriptor(v8::Local<v8::Name> key, const v8::PropertyCallbackInfo<v8::Value>& info) {
    auto* host = collection(info.Holder());
    std::string name;
    const auto index = visible_name(info.GetIsolate(), info.GetIsolate()->GetCurrentContext(), info.Holder(), host, key, name);
    if (index == -2) return v8::Intercepted::kYes;
    if (index < 0) return v8::Intercepted::kNo;
    auto context = info.GetIsolate()->GetCurrentContext();
    auto value = host->entry(info.GetIsolate(), context, index);
    if (!value.IsEmpty()) {
        auto descriptor = entry_descriptor(info.GetIsolate(), context, value, false);
        if (!descriptor.IsEmpty()) info.GetReturnValue().Set(descriptor);
    }
    return v8::Intercepted::kYes;
}

void configure_collection(v8::Local<v8::ObjectTemplate> object_template) {
    object_template->SetHandler(v8::NamedPropertyHandlerConfiguration(
        &named_get, &named_set, &named_query, &named_delete, &named_enumerate,
        &named_define, &named_descriptor));
    object_template->SetHandler(v8::IndexedPropertyHandlerConfiguration(
        &indexed_get, &indexed_set, &indexed_query, &indexed_delete, &indexed_enumerate,
        &indexed_define, &indexed_descriptor));
}

bool install_interface(v8::Isolate* isolate, v8::Local<v8::Context> context, PluginKind kind) {
    PluginHost seed(kind);
    const auto name = seed.prototype_key();
    auto prototype = web_interface_prototype(isolate, context, name);
    if (prototype.IsEmpty()) return false;
    auto marker = v8::Private::ForApi(isolate,
        v8_string(isolate, "iv8.plugins.installed." + name).As<v8::String>());
    if (prototype->HasPrivate(context, marker).FromMaybe(false)) return true;
    v8::Local<v8::Value> constructor;
    if (!prototype->GetPrivate(context, v8::Private::ForApi(isolate,
            v8::String::NewFromUtf8Literal(isolate, "iv8.webidl.constructor")))
            .ToLocal(&constructor) || !constructor->IsFunction()) return false;
    if (!prototype->Delete(context, v8::String::NewFromUtf8Literal(isolate, "constructor")).FromMaybe(false)) return false;
    if (!install_host_interface(isolate, context, &seed)) return false;
    for (const auto& member : seed.property_names()) {
        if (!prototype->HasOwnProperty(context, v8_string(isolate, member).As<v8::String>()).FromMaybe(false)) return false;
    }
    for (const auto& member : seed.method_names()) {
        if (!prototype->HasOwnProperty(context, v8_string(isolate, member).As<v8::String>()).FromMaybe(false)) return false;
    }
    if (!install_traced_api_data_property(isolate, context, prototype, "constructor",
            constructor, native_api_identity(isolate, prototype), "host_object",
            name + ".prototype", v8::DontEnum)) return false;
    if (kind != PluginKind::kMimeType) {
        v8::Local<v8::Value> array_constructor, array_prototype, values;
        if (!context->Global()->Get(context, v8::String::NewFromUtf8Literal(isolate, "Array"))
                .ToLocal(&array_constructor) || !array_constructor->IsObject() ||
            !array_constructor.As<v8::Object>()->Get(context,
                v8::String::NewFromUtf8Literal(isolate, "prototype")).ToLocal(&array_prototype) ||
            !array_prototype->IsObject() ||
            !array_prototype.As<v8::Object>()->Get(context,
                v8::String::NewFromUtf8Literal(isolate, "values")).ToLocal(&values) || !values->IsFunction()) return false;
        if (!install_traced_api_named_data_property(isolate, context, prototype,
                v8::Symbol::GetIterator(isolate), values, native_api_identity(isolate, prototype),
                "host_object", name + ".prototype", v8::DontEnum)) return false;
    }
    return prototype->SetPrivate(context, marker, v8::True(isolate)).FromMaybe(false);
}

}  // namespace

bool install_plugin_interface(v8::Isolate* isolate, v8::Local<v8::Context> context) {
    auto runtime_origin = access_runtime_scope(isolate);
    for (const auto kind : {PluginKind::kPlugin, PluginKind::kPluginArray,
                           PluginKind::kMimeType, PluginKind::kMimeTypeArray}) {
        if (!install_interface(isolate, context, kind)) return false;
    }
    return true;
}

PluginCollections create_plugin_collections(v8::Isolate* isolate,
    v8::Local<v8::Context> context, PageState* owner, bool pdf_enabled) {
    auto plugins = std::make_unique<PluginHost>(PluginKind::kPluginArray, owner);
    auto mime_types = std::make_unique<PluginHost>(PluginKind::kMimeTypeArray, owner);
    auto* plugins_host = plugins.get();
    auto* mime_types_host = mime_types.get();
    PluginCollections result{owner->adopt_host_object(isolate, context, std::move(plugins)),
                             owner->adopt_host_object(isolate, context, std::move(mime_types))};
    if (!pdf_enabled) return result;
    v8::Local<v8::Object> first_plugin;
    for (std::size_t index = 0; index < kPluginNames.size(); ++index) {
        auto host = std::make_unique<PluginHost>(PluginKind::kPlugin, owner, index);
        auto* raw = host.get();
        auto wrapper = owner->adopt_host_object(isolate, context, std::move(host));
        raw->set_wrapper(isolate, wrapper);
        plugins_host->append(isolate, wrapper);
        if (index == 0) first_plugin = wrapper;
    }
    for (std::size_t index = 0; index < kMimeNames.size(); ++index) {
        auto host = std::make_unique<PluginHost>(PluginKind::kMimeType, owner, index);
        host->set_enabled_plugin(isolate, first_plugin);
        auto wrapper = owner->adopt_host_object(isolate, context, std::move(host));
        mime_types_host->append(isolate, wrapper);
    }
    return result;
}

}  // namespace iv8::browser
