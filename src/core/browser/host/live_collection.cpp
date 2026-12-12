#include "live_collection.h"

#include <algorithm>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "iv8/access_summary.h"
#include "iv8/web_method.h"
#include "../dom/dom_query.h"
#include "../dom/selector_match.h"
#include "../internal/trace_hooks.h"
#include "../window/window_trace_support.h"
#include "document_host.h"

namespace iv8::browser {

std::vector<DomNode*> DocumentHost::collection_nodes(const LiveCollectionBinding& binding) const {
    if (binding.kind == "window-name" || binding.kind == "form-name") {
        return named_collection_nodes(binding);
    }
    if (binding.kind == "tag-ns") {
        const auto predicate = [&binding](const DomNode* node) {
            return node->kind == NodeKind::Element &&
                (binding.namespace_uri == "*" || binding.namespace_uri == node->namespace_uri) &&
                (binding.query == "*" || binding.query == (node->local_name.empty() ? node->tag : node->local_name));
        };
        if (binding.root == nullptr) return collect(predicate);
        std::vector<DomNode*> nodes;
        for (auto* child : binding.root->children) collect_matching(child, predicate, nodes);
        return nodes;
    }
    const auto tokens = split_class_tokens(binding.query);
    const auto predicate = binding.kind == "tag" ? tag_predicate(binding.query) :
        std::function<bool(const DomNode*)>([tokens](const DomNode* node) {
            return !tokens.empty() && has_all_class_tokens(node, tokens);
        });
    if (binding.root == nullptr) return collect(predicate);
    std::vector<DomNode*> nodes;
    for (auto child : binding.root->children) collect_matching(child, predicate, nodes);
    return nodes;
}

LiveCollectionBinding* collection_binding(v8::Local<v8::Object> object) {
    if (object->InternalFieldCount() != 2) return nullptr;
    return static_cast<LiveCollectionBinding*>(object->GetAlignedPointerFromInternalField(0, v8::kEmbedderDataTypeTagDefault));
}

namespace {

const char* collection_label(v8::Local<v8::Object> object) {
    return object->InternalFieldCount() == 2 && object->GetInternalField(1).As<v8::Value>()->IsTrue()
        ? "HTMLAllCollection" : "HTMLCollection";
}

void collection_missing(v8::Isolate* isolate, LiveCollectionBinding* binding,
                         v8::Local<v8::Object> object, const std::string& member) {
    auto* trace = access_trace_from_isolate(isolate);
    if (trace != nullptr) (void)trace->record(binding, "host_object",
        collection_label(object), member, AccessOperation::kGetProbe, "missing");
}

std::uint64_t collection_method_property_record(v8::Isolate* isolate,
    v8::Local<v8::Object> receiver, v8::Local<v8::Array> data,
    const char* member, AccessOperation operation) {
    if (auto* binding = collection_binding(receiver)) {
        return access_trace_record(isolate, binding, "host_object",
            collection_label(receiver), member, operation);
    }
    v8::Local<v8::Value> label;
    if (!data->Get(isolate->GetCurrentContext(), 1).ToLocal(&label) || !label->IsString()) return 0;
    v8::String::Utf8Value text(isolate, label);
    return *text == nullptr ? 0 : native_api_trace_record(isolate, receiver, *text, member, operation);
}

void collection_method_getter(v8::Local<v8::Name> property,
    const v8::PropertyCallbackInfo<v8::Value>& info) {
    auto isolate = info.GetIsolate();
    auto data = info.Data().As<v8::Array>();
    v8::String::Utf8Value member(isolate, property);
    const auto sequence = *member == nullptr ? 0 : collection_method_property_record(
        isolate, info.Holder(), data, *member, AccessOperation::kGet);
    AccessPropertyCompletion completion(isolate, sequence, info);
    v8::Local<v8::Value> value;
    if (data->Get(isolate->GetCurrentContext(), 0).ToLocal(&value)) info.GetReturnValue().Set(value);
}

void collection_method_setter(v8::Local<v8::Name> property,
    v8::Local<v8::Value> value, const v8::PropertyCallbackInfo<void>& info) {
    auto isolate = info.GetIsolate();
    auto data = info.Data().As<v8::Array>();
    v8::String::Utf8Value member(isolate, property);
    const auto sequence = *member == nullptr ? 0 : collection_method_property_record(
        isolate, info.Holder(), data, *member, AccessOperation::kSet);
    AccessPropertySetCompletion completion(isolate, sequence, info, value);
    (void)data->CreateDataProperty(isolate->GetCurrentContext(), 0, value);
}

void complete_collection_has(v8::Isolate* isolate, std::uint64_t sequence, bool present) {
    if (sequence == 0) return;
    try {
        AccessCompletion completion;
        completion.outcome = "returned";
        completion.return_summary = present ? "boolean:true" : "boolean:false";
        if (auto* trace = access_trace_from_isolate(isolate)) trace->complete(sequence, std::move(completion));
    } catch (...) {}
}

bool real_collection_named_on_chain(v8::Isolate* isolate, v8::Local<v8::Context> context,
                                    v8::Local<v8::Object> holder, v8::Local<v8::Name> name) {
    auto runtime_origin = access_runtime_scope(isolate);
    v8::Local<v8::Value> current = holder;
    for (int depth = 0; depth < 1000 && current->IsObject(); ++depth) {
        if (current->IsProxy()) return true;
        auto object = current.As<v8::Object>();
        if (object->HasRealNamedProperty(context, name).FromMaybe(false)) return true;
        current = object->GetPrototype();
    }
    return false;
}

bool real_collection_index_on_chain(v8::Isolate* isolate, v8::Local<v8::Context> context,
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

v8::Intercepted collection_index_noop_set(std::uint32_t index, v8::Local<v8::Value> value,
    const v8::PropertyCallbackInfo<v8::Boolean>& info) {
    if (auto* trace = access_trace_from_isolate(info.GetIsolate());
        trace != nullptr && trace->enabled()) {
        if (auto* binding = collection_binding(info.Holder())) {
            if (index < binding->document->collection_nodes(*binding).size()) {
                trace_read_only_write(info.GetIsolate(), info.Holder(),
                    v8_string(info.GetIsolate(), std::to_string(index)).As<v8::String>(), value, true);
            }
            trace->mark_setter_passthrough(binding, std::to_string(index));
        }
    }
    return v8::Intercepted::kNo;
}

v8::Intercepted collection_index_descriptor(std::uint32_t index,
    const v8::PropertyCallbackInfo<v8::Value>& info) {
    auto binding = collection_binding(info.Holder());
    if (binding == nullptr) return v8::Intercepted::kNo;
    auto nodes = binding->document->collection_nodes(*binding);
    if (index >= nodes.size()) return v8::Intercepted::kNo;
    auto* isolate = info.GetIsolate();
    auto context = isolate->GetCurrentContext();
    auto value = binding->document->wrap_node(isolate, context, nodes[index]);
    auto descriptor = v8::Object::New(isolate);
    if (descriptor->CreateDataProperty(context, v8::String::NewFromUtf8Literal(isolate, "value"), value).FromMaybe(false) &&
        descriptor->CreateDataProperty(context, v8::String::NewFromUtf8Literal(isolate, "writable"), v8::False(isolate)).FromMaybe(false) &&
        descriptor->CreateDataProperty(context, v8::String::NewFromUtf8Literal(isolate, "enumerable"), v8::True(isolate)).FromMaybe(false) &&
        descriptor->CreateDataProperty(context, v8::String::NewFromUtf8Literal(isolate, "configurable"), v8::True(isolate)).FromMaybe(false)) {
        info.GetReturnValue().Set(descriptor);
    }
    return v8::Intercepted::kYes;
}

v8::Intercepted collection_name_noop_set(v8::Local<v8::Name> name, v8::Local<v8::Value> value,
    const v8::PropertyCallbackInfo<v8::Boolean>& info) {
    trace_read_only_write(info.GetIsolate(), info.Holder(), name, value);
    if (!name.IsEmpty() && name->IsString()) {
        if (auto* trace = access_trace_from_isolate(info.GetIsolate());
            trace != nullptr && trace->enabled()) {
            if (auto* binding = collection_binding(info.Holder())) {
                v8::String::Utf8Value text(info.GetIsolate(), name);
                if (*text != nullptr) {
                    trace->mark_setter_passthrough(binding,
                        std::string_view(*text, static_cast<std::size_t>(text.length())));
                }
            }
        }
    }
    return v8::Intercepted::kNo;
}

}  // namespace

v8::Intercepted collection_index(std::uint32_t index,
    const v8::PropertyCallbackInfo<v8::Value>& info) {
    auto binding = collection_binding(info.Holder());
    if (binding == nullptr) return v8::Intercepted::kNo;
    auto nodes = binding->document->collection_nodes(*binding);
    const auto member = std::to_string(index);
    if (index >= nodes.size()) {
        collection_missing(info.GetIsolate(), binding, info.Holder(), member);
        return v8::Intercepted::kNo;
    }
    const auto sequence = access_trace_record(info.GetIsolate(), binding, "host_object",
        collection_label(info.Holder()), member.c_str(), AccessOperation::kGet);
    AccessPropertyCompletion completion(info.GetIsolate(), sequence, info);
    info.GetReturnValue().Set(binding->document->wrap_node(info.GetIsolate(),
        info.GetIsolate()->GetCurrentContext(), nodes[index]));
    return v8::Intercepted::kYes;
}

v8::Intercepted collection_index_query(std::uint32_t index,
    const v8::PropertyCallbackInfo<v8::Integer>& info) {
    auto binding = collection_binding(info.Holder());
    if (binding == nullptr) return v8::Intercepted::kNo;
    auto* isolate = info.GetIsolate();
    const auto member = std::to_string(index);
    const bool in_bounds = index < binding->document->collection_nodes(*binding).size();
    bool suppress = false;
    if (auto* trace = access_trace_from_isolate(isolate)) {
        suppress = trace->consume_setter_passthrough(binding, member);
    }
    if (!suppress) {
        const bool present = in_bounds ||
            real_collection_index_on_chain(isolate, isolate->GetCurrentContext(), info.Holder(), index);
        const auto seq = access_trace_record(isolate, binding, "host_object",
            collection_label(info.Holder()), member.c_str(), AccessOperation::kHas);
        complete_collection_has(isolate, seq, present);
    }
    if (!in_bounds)
        return v8::Intercepted::kNo;
    info.GetReturnValue().Set(static_cast<int>(v8::ReadOnly));
    return v8::Intercepted::kYes;
}

void collection_indices(const v8::PropertyCallbackInfo<v8::Array>& info) {
    auto binding = collection_binding(info.Holder());
    if (binding == nullptr) return;
    auto* isolate = info.GetIsolate();
    const auto seq = access_trace_record(isolate, binding, "host_object",
        collection_label(info.Holder()), "", AccessOperation::kOwnKeys);
    auto nodes = binding->document->collection_nodes(*binding);
    auto array = v8::Array::New(isolate, static_cast<int>(nodes.size()));
    for (std::uint32_t index = 0; index < nodes.size(); ++index)
        (void)array->Set(isolate->GetCurrentContext(), index,
            v8::Integer::NewFromUnsigned(isolate, index));
    if (seq != 0) {
        try {
            AccessCompletion completion;
            completion.outcome = "returned";
            completion.return_summary = "array";
            if (auto* trace = access_trace_from_isolate(isolate)) trace->complete(seq, std::move(completion));
        } catch (...) {}
    }
    info.GetReturnValue().Set(array);
}

DomNode* collection_named(LiveCollectionBinding* binding, const std::string& name) {
    if (name.empty()) return nullptr;
    for (auto node : binding->document->collection_nodes(*binding)) {
        auto found = node->attributes.find("name");
        if (node->id == name || (found != node->attributes.end() && found->second == name))
            return node;
    }
    return nullptr;
}

v8::Intercepted collection_name(v8::Local<v8::Name> name,
    const v8::PropertyCallbackInfo<v8::Value>& info) {
    if (name->IsSymbol()) {
        trace_symbol_lookup(info.GetIsolate(), info.Holder(), name, AccessOperation::kGetProbe);
        return v8::Intercepted::kNo;
    }
    if (!name->IsString()) return v8::Intercepted::kNo;
    auto binding = collection_binding(info.Holder());
    if (binding == nullptr) return v8::Intercepted::kNo;
    // A real property hides the legacy name, as with a non-masking getter.
    if (real_collection_named_on_chain(info.GetIsolate(), info.GetIsolate()->GetCurrentContext(),
                                       info.Holder(), name)) return v8::Intercepted::kNo;
    v8::String::Utf8Value text(info.GetIsolate(), name);
    const std::string member = *text != nullptr ? *text : "";
    auto node = collection_named(binding, member);
    if (node == nullptr) {
        collection_missing(info.GetIsolate(), binding, info.Holder(), member);
        return v8::Intercepted::kNo;
    }
    const auto sequence = access_trace_record(info.GetIsolate(), binding, "host_object",
        collection_label(info.Holder()), member.c_str(), AccessOperation::kGet);
    AccessPropertyCompletion completion(info.GetIsolate(), sequence, info);
    info.GetReturnValue().Set(binding->document->wrap_node(info.GetIsolate(),
        info.GetIsolate()->GetCurrentContext(), node));
    return v8::Intercepted::kYes;
}

v8::Intercepted collection_name_query(v8::Local<v8::Name> name,
    const v8::PropertyCallbackInfo<v8::Integer>& info) {
    if (name->IsSymbol()) {
        trace_symbol_lookup(info.GetIsolate(), info.Holder(), name, AccessOperation::kHas);
        return v8::Intercepted::kNo;
    }
    if (!name->IsString()) return v8::Intercepted::kNo;
    auto binding = collection_binding(info.Holder());
    if (binding == nullptr) return v8::Intercepted::kNo;
    auto* isolate = info.GetIsolate();
    auto context = isolate->GetCurrentContext();
    v8::String::Utf8Value text(isolate, name);
    const std::string member = *text != nullptr ? *text : "";
    auto node = real_collection_named_on_chain(isolate, context, info.Holder(), name)
        ? nullptr : collection_named(binding, member);
    if (node == nullptr) {
        if (auto* trace = access_trace_from_isolate(isolate);
            trace != nullptr && trace->consume_setter_passthrough(binding, member)) {
            return v8::Intercepted::kNo;
        }
        const bool present = real_collection_named_on_chain(isolate, context, info.Holder(), name);
        const auto seq = access_trace_record(isolate, binding, "host_object",
            collection_label(info.Holder()), member.c_str(), AccessOperation::kHas);
        complete_collection_has(isolate, seq, present);
        return v8::Intercepted::kNo;
    }
    const auto seq = access_trace_record(isolate, binding, "host_object",
        collection_label(info.Holder()), member.c_str(), AccessOperation::kHas);
    complete_collection_has(isolate, seq, true);
    info.GetReturnValue().Set(static_cast<int>(v8::ReadOnly | v8::DontEnum));
    return v8::Intercepted::kYes;
}

v8::Intercepted collection_name_descriptor(v8::Local<v8::Name> name,
    const v8::PropertyCallbackInfo<v8::Value>& info) {
    if (!name->IsString()) return v8::Intercepted::kNo;
    auto binding = collection_binding(info.Holder());
    if (binding == nullptr) return v8::Intercepted::kNo;
    auto* isolate = info.GetIsolate();
    auto context = isolate->GetCurrentContext();
    // A real property hides the legacy name, as with a non-masking getter.
    if (real_collection_named_on_chain(info.GetIsolate(), info.GetIsolate()->GetCurrentContext(),
                                       info.Holder(), name)) return v8::Intercepted::kNo;
    v8::String::Utf8Value text(isolate, name);
    const std::string member = *text != nullptr ? *text : "";
    auto node = collection_named(binding, member);
    if (node == nullptr) return v8::Intercepted::kNo;
    auto value = binding->document->wrap_node(isolate, context, node);
    auto descriptor = v8::Object::New(isolate);
    if (descriptor->CreateDataProperty(context, v8::String::NewFromUtf8Literal(isolate, "value"), value).FromMaybe(false) &&
        descriptor->CreateDataProperty(context, v8::String::NewFromUtf8Literal(isolate, "writable"), v8::False(isolate)).FromMaybe(false) &&
        descriptor->CreateDataProperty(context, v8::String::NewFromUtf8Literal(isolate, "enumerable"), v8::False(isolate)).FromMaybe(false) &&
        descriptor->CreateDataProperty(context, v8::String::NewFromUtf8Literal(isolate, "configurable"), v8::True(isolate)).FromMaybe(false)) {
        info.GetReturnValue().Set(descriptor);
    }
    return v8::Intercepted::kYes;
}

// Each function carries its defining prototype and collection kind. A forged
// receiver cannot select the label or borrow the other collection's brand.
struct CollectionCallback {
    LiveCollectionBinding* binding;
    v8::Local<v8::Object> prototype;
    bool all;
    bool named;

    std::uint64_t record(v8::Isolate* isolate, const char* member, AccessOperation operation) const {
        if (!binding) {
            return native_api_trace_record(isolate, prototype,
                all ? "HTMLAllCollection.prototype" : "HTMLCollection.prototype", member, operation);
        }
        return access_trace_record(isolate, binding, "host_object",
            all ? "HTMLAllCollection" : "HTMLCollection", member, operation);
    }
};

bool collection_callback(const v8::FunctionCallbackInfo<v8::Value>& info, CollectionCallback& call) {
    auto data = info.Data().As<v8::Array>();
    auto context = info.GetIsolate()->GetCurrentContext();
    v8::Local<v8::Value> prototype, all, named;
    if (!data->Get(context, 0).ToLocal(&prototype) ||
        !data->Get(context, 1).ToLocal(&all) ||
        !data->Get(context, 2).ToLocal(&named)) return false;
    call.prototype = prototype.As<v8::Object>();
    call.all = all->IsTrue();
    call.named = named->IsTrue();
    call.binding = collection_binding(info.This());
    if (call.binding && info.This()->GetInternalField(1).As<v8::Value>()->IsTrue() != call.all) {
        call.binding = nullptr;
    }
    return true;
}

void collection_length(const v8::FunctionCallbackInfo<v8::Value>& info) {
    CollectionCallback call;
    if (!collection_callback(info, call)) return;
    auto* binding = call.binding;
    const auto sequence = call.record(info.GetIsolate(), "length", AccessOperation::kGet);
    AccessFunctionPropertyCompletion completion(info.GetIsolate(), sequence, info, AccessOperation::kGet);
    if (binding == nullptr) {
        info.GetIsolate()->ThrowException(v8::Exception::TypeError(
            v8::String::NewFromUtf8Literal(info.GetIsolate(), "Illegal invocation")));
        return;
    }
    info.GetReturnValue().Set(static_cast<std::uint32_t>(
        binding->document->collection_nodes(*binding).size()));
}

void collection_item(const v8::FunctionCallbackInfo<v8::Value>& info) {
    auto isolate = info.GetIsolate();
    auto context = isolate->GetCurrentContext();
    CollectionCallback call;
    if (!collection_callback(info, call)) return;
    auto* binding = call.binding;
    const char* member = call.named ? "namedItem" : "item";
    const auto sequence = call.record(isolate, member, AccessOperation::kCall);
    AccessCallCompletion completion(isolate, sequence, info);
    watch_record(isolate, call.all ? "HTMLAllCollection" : "HTMLCollection", member);
    if (binding == nullptr) {
        isolate->ThrowException(v8::Exception::TypeError(v8::String::NewFromUtf8Literal(isolate, "Illegal invocation")));
        return;
    }
    v8::Local<v8::Value> argument = info.Length() ? info[0] :
        v8::Local<v8::Value>(v8::Undefined(isolate));
    DomNode* node = nullptr;
    if (call.named) {
        v8::Local<v8::String> name;
        if (!argument->ToString(context).ToLocal(&name)) return;
        v8::String::Utf8Value text(isolate, name);
        node = collection_named(binding, *text != nullptr ? *text : "");
    } else {
        auto index = argument->Uint32Value(context);
        if (index.IsNothing()) return;
        auto nodes = binding->document->collection_nodes(*binding);
        if (index.FromJust() < nodes.size()) node = nodes[index.FromJust()];
    }
    info.GetReturnValue().Set(binding->document->wrap_node(isolate, context, node));
}

void all_collection_call(const v8::FunctionCallbackInfo<v8::Value>& info) {
    auto isolate = info.GetIsolate();
    auto context = isolate->GetCurrentContext();
    auto binding = static_cast<LiveCollectionBinding*>(info.Data().As<v8::External>()->Value(v8::kExternalPointerTypeTagDefault));
    const auto sequence = access_trace_record(isolate, binding, "host_object",
        "HTMLAllCollection", "[[Call]]", AccessOperation::kCall);
    AccessCallCompletion completion(isolate, sequence, info);
    watch_record(isolate, "HTMLAllCollection", "[[Call]]");
    if (info.Length() == 0) { info.GetReturnValue().Set(v8::Null(isolate)); return; }
    v8::Local<v8::String> value;
    if (!info[0]->ToString(context).ToLocal(&value)) return;
    v8::String::Utf8Value name(isolate, value);
    DomNode* node = collection_named(binding, *name != nullptr ? *name : "");
    info.GetReturnValue().Set(binding->document->wrap_node(isolate, context, node));
}

v8::Local<v8::Object> DocumentHost::live_collection(v8::Isolate* isolate,
    v8::Local<v8::Context> context, DomNode* root, const std::string& kind,
    const std::string& query, bool all, const std::string& namespace_uri) {
    auto binding = std::make_unique<LiveCollectionBinding>(LiveCollectionBinding{this, root, kind, query, namespace_uri});
    auto raw = binding.get();
    collections_.push_back(std::move(binding));
    auto object_template = v8::ObjectTemplate::New(isolate);
    object_template->SetInternalFieldCount(2); // Distinct from a HostObject wrapper.
    object_template->SetHandler(v8::IndexedPropertyHandlerConfiguration(
        &collection_index, &collection_index_noop_set, &collection_index_query, nullptr,
        &collection_indices, nullptr, &collection_index_descriptor));
    object_template->SetHandler(v8::NamedPropertyHandlerConfiguration(&collection_name,
        &collection_name_noop_set, &collection_name_query, nullptr, nullptr, nullptr,
        &collection_name_descriptor));
    if (all) {
        object_template->MarkAsUndetectable();
        object_template->SetCallAsFunctionHandler(&all_collection_call,
            v8::External::New(isolate, raw, v8::kExternalPointerTypeTagDefault));
    }
    v8::Local<v8::Object> object;
    if (!object_template->NewInstance(context).ToLocal(&object)) return v8::Object::New(isolate);
    object->SetAlignedPointerInInternalField(0, raw, v8::kEmbedderDataTypeTagDefault);
    object->SetInternalField(1, v8::Boolean::New(isolate, all));
    auto cache_key = v8::Private::ForApi(isolate, v8::String::NewFromUtf8Literal(isolate,
        "iv8.collection.prototypes"));
    v8::Local<v8::Value> cached;
    if (!context->Global()->GetPrivate(context, cache_key).ToLocal(&cached)) return object;
    v8::Local<v8::Object> prototypes = cached->IsObject() ? cached.As<v8::Object>() : v8::Object::New(isolate);
    (void)context->Global()->SetPrivate(context, cache_key, prototypes);
    const auto class_name = v8_string(isolate, all ? "HTMLAllCollection" : "HTMLCollection").As<v8::String>();
    if (!prototypes->Get(context, class_name).ToLocal(&cached)) return object;
    v8::Local<v8::Object> prototype;
    if (cached->IsObject()) prototype = cached.As<v8::Object>();
    else {
        prototype = v8::Object::New(isolate);
        v8::Local<v8::Function> getter;
        const auto callback_data = [&](bool named) {
            v8::Local<v8::Value> values[] = {prototype, v8::Boolean::New(isolate, all),
                                             v8::Boolean::New(isolate, named)};
            return v8::Array::New(isolate, values, 3);
        };
        if (!make_web_method(isolate, context, "get length", 0, &collection_length,
                             callback_data(false)).ToLocal(&getter)) return object;
        v8::PropertyDescriptor length(getter, v8::Undefined(isolate));
        length.set_enumerable(true); length.set_configurable(true);
        (void)prototype->DefineProperty(context, v8::String::NewFromUtf8Literal(isolate, "length"), length);
        for (const auto& name : {"item", "namedItem"}) {
            v8::Local<v8::Function> method;
            const bool named = std::string_view(name) == "namedItem";
            if (!make_web_method(isolate, context, name, all && !named ? 0 : 1, &collection_item,
                                 callback_data(named)).ToLocal(&method)) return object;
            auto data = v8::Array::New(isolate, 2);
            if (!data->CreateDataProperty(context, 0, method).FromMaybe(false) ||
                !data->CreateDataProperty(context, 1, v8_string(isolate,
                    all ? "HTMLAllCollection.prototype" : "HTMLCollection.prototype")).FromMaybe(false)) return object;
            (void)prototype->SetNativeDataProperty(context, v8_string(isolate, name).As<v8::String>(),
                &collection_method_getter, &collection_method_setter, data);
        }
        (void)install_traced_api_named_data_property(isolate, context, prototype,
            v8::Symbol::GetToStringTag(isolate), class_name, native_api_identity(isolate, prototype),
            "host_object", all ? "HTMLAllCollection.prototype" : "HTMLCollection.prototype",
            static_cast<v8::PropertyAttribute>(v8::ReadOnly | v8::DontEnum));
        v8::Local<v8::Value> iterator;
        if (v8::Array::New(isolate)->Get(context, v8::Symbol::GetIterator(isolate)).ToLocal(&iterator))
            (void)install_traced_api_named_data_property(isolate, context, prototype,
                v8::Symbol::GetIterator(isolate), iterator, native_api_identity(isolate, prototype),
                "host_object", all ? "HTMLAllCollection.prototype" : "HTMLCollection.prototype", v8::DontEnum);
        (void)prototypes->Set(context, class_name, prototype);
    }
    (void)object->SetPrototype(context, prototype);
    return object;
}

}  // namespace iv8::browser
