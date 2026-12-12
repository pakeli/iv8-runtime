#include "window_trace_support.h"

#include <limits>
#include <string>
#include <unordered_map>

#include "iv8/access_origin.h"
#include "iv8/access_summary.h"
#include "iv8/host_object.h"
#include "../internal/trace_hooks.h"

namespace iv8::browser {

namespace {

v8::Local<v8::Private> api_object_meta_key(v8::Isolate* isolate) {
    return v8::Private::ForApi(isolate,
        v8::String::NewFromUtf8Literal(isolate, "iv8.trace.api-object-meta"));
}

class ApiTraceStoreHost : public HostObject {
    struct StructureIdentity {
        ApiTraceStoreHost* store;
        AccessTrace* trace;
        v8::Global<v8::Object> handler;
    };

    static void release_structure(const v8::WeakCallbackInfo<StructureIdentity>& info) {
        auto* identity = info.GetParameter();
        identity->handler.Reset();
        identity->trace->forget_identity(identity);
        identity->store->structures_.erase(identity);
    }

public:
    std::string global_name() const override { return {}; }
    std::vector<std::string> property_names() const override { return {}; }
    std::vector<std::string> method_names() const override { return {}; }
    v8::Local<v8::Value> get_property(v8::Isolate* isolate, v8::Local<v8::Context>,
        const std::string&) override { return v8::Undefined(isolate); }
    v8::Local<v8::Value> call_method(v8::Isolate* isolate, v8::Local<v8::Context>,
        const std::string&, const v8::FunctionCallbackInfo<v8::Value>&) override {
        return v8::Undefined(isolate);
    }
    void release_v8_handles() noexcept override {
        structures_.clear();
        species_.Reset();
        match_all_.Reset();
        handler_template_.Reset();
    }
    // Each temporary snapshot owns one handler. The weak handle keeps native
    // identity stable across log drains without rooting the JS snapshot.
    void* track_structure(v8::Isolate* isolate, AccessTrace* trace,
                          v8::Local<v8::Object> handler) {
        auto entry = std::make_unique<StructureIdentity>();
        entry->store = this;
        entry->trace = trace;
        entry->handler.Reset(isolate, handler);
        auto* identity = entry.get();
        structures_.emplace(identity, std::move(entry));
        identity->handler.SetWeak(identity, release_structure, v8::WeakCallbackType::kParameter);
        return identity;
    }
    std::size_t structure_count() const { return structures_.size(); }
    // These two standard symbols have no v8::Symbol accessor in the pinned SDK.
    // Cache their actual identities before any script can replace global Symbol.
    bool capture_symbols(v8::Isolate* isolate, v8::Local<v8::Context> context) {
        v8::Local<v8::Value> ctor, species, match_all;
        if (!context->Global()->Get(context, v8::String::NewFromUtf8Literal(isolate, "Symbol"))
                .ToLocal(&ctor) || !ctor->IsObject() ||
            !ctor.As<v8::Object>()->Get(context, v8::String::NewFromUtf8Literal(isolate, "species"))
                .ToLocal(&species) || !species->IsSymbol() ||
            !ctor.As<v8::Object>()->Get(context, v8::String::NewFromUtf8Literal(isolate, "matchAll"))
                .ToLocal(&match_all) || !match_all->IsSymbol()) return false;
        species_.Reset(isolate, species.As<v8::Symbol>());
        match_all_.Reset(isolate, match_all.As<v8::Symbol>());
        return true;
    }
    const char* extra_symbol_name(v8::Isolate* isolate, v8::Local<v8::Name> key) const {
        if (key == species_.Get(isolate)) return "Symbol.species";
        if (key == match_all_.Get(isolate)) return "Symbol.matchAll";
        return nullptr;
    }
    const void* callback_identity(const char* owner) {
        // Never attach diagnostic metadata to a rejected (possibly revoked)
        // receiver. One native token per binding family and generation.
        return &callback_tokens_[owner];
    }
    const void* allocate() {
        tokens_.push_back(std::make_unique<char>(0));
        return tokens_.back().get();
    }
    v8::Local<v8::ObjectTemplate> ensure_handler_template(v8::Isolate* isolate) {
        if (handler_template_.IsEmpty()) {
            auto tpl = v8::ObjectTemplate::New(isolate);
            tpl->SetInternalFieldCount(3);
            handler_template_.Reset(isolate, tpl);
        }
        return handler_template_.Get(isolate);
    }
    void arm_promise_then_suppression(const void* identity) noexcept {
        suppress_promise_then_identity_ = identity;
    }
    bool consume_promise_then_suppression(const void* identity) noexcept {
        if (identity != nullptr && suppress_promise_then_identity_ == identity) {
            suppress_promise_then_identity_ = nullptr;
            return true;
        }
        return false;
    }
private:
    std::unordered_map<StructureIdentity*, std::unique_ptr<StructureIdentity>> structures_;
    std::unordered_map<std::string, char> callback_tokens_;
    std::vector<std::unique_ptr<char>> tokens_;
    v8::Global<v8::ObjectTemplate> handler_template_;
    v8::Global<v8::Symbol> species_;
    v8::Global<v8::Symbol> match_all_;
    const void* suppress_promise_then_identity_ = nullptr;
};

ApiTraceStoreHost* api_trace_store_from_context(v8::Isolate* isolate,
                                                v8::Local<v8::Context> context) {
    v8::Local<v8::Value> store_value;
    if (!context->Global()
             ->GetPrivate(context, v8::Private::ForApi(
                                       isolate, v8::String::NewFromUtf8Literal(
                                                    isolate, "iv8.trace.api-object-store")))
             .ToLocal(&store_value) ||
        !store_value->IsExternal()) {
        return nullptr;
    }
    return static_cast<ApiTraceStoreHost*>(
        store_value.As<v8::External>()->Value(v8::kExternalPointerTypeTagDefault));
}

v8::Local<v8::Private> returned_structure_proto_key(v8::Isolate* isolate) {
    return v8::Private::ForApi(isolate,
        v8::String::NewFromUtf8Literal(isolate, "iv8.trace.returned-structure-proto"));
}

v8::Local<v8::Private> api_trace_store_key(v8::Isolate* isolate) {
    return v8::Private::ForApi(isolate,
        v8::String::NewFromUtf8Literal(isolate, "iv8.trace.api-object-store"));
}

bool read_only_descriptor(v8::Isolate* isolate, v8::Local<v8::Object> holder,
                          v8::Local<v8::Name> key) {
    auto context = isolate->GetCurrentContext();
    for (int depth = 0; depth < 128 && !holder->IsProxy(); ++depth) {
        const auto own = holder->HasRealNamedProperty(context, key);
        if (own.IsNothing()) return false;
        if (own.FromJust()) {
            const auto attrs = holder->GetRealNamedPropertyAttributes(context, key);
            if (attrs.FromMaybe(v8::None) & v8::ReadOnly) return true;
            // V8 also classifies Web IDL accessor pairs as callbacks. A
            // missing setter is visible only on the actual descriptor. The
            // runtime origin suppresses native data materialization noise.
            v8::Local<v8::Value> descriptor, setter;
            auto set = v8::String::NewFromUtf8Literal(isolate, "set");
            return holder->GetOwnPropertyDescriptor(context, key).ToLocal(&descriptor) &&
                descriptor->IsObject() &&
                descriptor.As<v8::Object>()->HasOwnProperty(context, set).FromMaybe(false) &&
                descriptor.As<v8::Object>()->Get(context, set).ToLocal(&setter) &&
                setter->IsUndefined();
        }
        auto parent = holder->GetPrototype();
        if (!parent->IsObject()) break;
        holder = parent.As<v8::Object>();
    }
    return false;
}

std::uint64_t data_trace_record(v8::Isolate* isolate, v8::Local<v8::Array> data,
    v8::Local<v8::Object> receiver, const char* member, AccessOperation operation,
    bool symbol_key = false) {
    if (data->Length() == 1) return window_trace_record(isolate, member, operation);
    auto* trace = access_trace_from_isolate(isolate);
    if (trace == nullptr || !trace->enabled()) return 0;
    auto context = isolate->GetCurrentContext();
    v8::Local<v8::Value> identity, type, label;
    if (!data->Get(context, 1).ToLocal(&identity) || !identity->IsExternal() ||
        !data->Get(context, 2).ToLocal(&type) || !data->Get(context, 3).ToLocal(&label)) return 0;
    v8::String::Utf8Value type_text(isolate, type), label_text(isolate, label);
    if (*type_text == nullptr || *label_text == nullptr) return 0;
    const void* native_identity = identity.As<v8::External>()->Value(v8::kExternalPointerTypeTagDefault);
    if (data->Length() > 4) {
        v8::Local<v8::Value> use_receiver;
        if (!data->Get(context, 4).ToLocal(&use_receiver)) return 0;
        if (use_receiver->IsTrue()) {
            if (const auto* resolved = native_api_identity(isolate, receiver)) native_identity = resolved;
        }
    }
    return trace->record(native_identity,
        *type_text, *label_text, member, operation, {}, symbol_key ? "symbol" : "");
}

void window_data_getter(v8::Local<v8::Name> property,
                         const v8::PropertyCallbackInfo<v8::Value>& info) {
    auto isolate = info.GetIsolate();
    auto context = isolate->GetCurrentContext();
    const bool symbol_key = property->IsSymbol();
    const auto member = trace_member_name(isolate, property);
    const auto sequence = data_trace_record(isolate, info.Data().As<v8::Array>(),
        info.Holder(), member.c_str(), AccessOperation::kGet, symbol_key);
    AccessPropertyCompletion completion(isolate, sequence, info);
    v8::Local<v8::Value> value;
    if (info.Data().As<v8::Array>()->Get(context, 0).ToLocal(&value)) {
        info.GetReturnValue().Set(value);
    }
}

void window_data_setter(v8::Local<v8::Name> property,
                         v8::Local<v8::Value> value,
                         const v8::PropertyCallbackInfo<void>& info) {
    auto isolate = info.GetIsolate();
    auto context = isolate->GetCurrentContext();
    const bool symbol_key = property->IsSymbol();
    const auto member = trace_member_name(isolate, property);
    const auto sequence = data_trace_record(isolate, info.Data().As<v8::Array>(),
        info.Holder(), member.c_str(), AccessOperation::kSet, symbol_key);
    AccessPropertySetCompletion completion(isolate, sequence, info, value);
    if (!info.Data().As<v8::Array>()->CreateDataProperty(context, 0, value).FromMaybe(false)) return;
}

bool read_returned_structure_meta(v8::Isolate* isolate,
    v8::Local<v8::Value> holder_val, const void** out_identity,
    std::string* out_label) {
    if (holder_val.IsEmpty() || !holder_val->IsObject() || holder_val->IsProxy()) {
        return false;
    }
    auto holder = holder_val.As<v8::Object>();
    if (holder->InternalFieldCount() != 3 ||
        holder->GetAlignedPointerFromInternalField(
            0, v8::kEmbedderDataTypeTagDefault) !=
            returned_structure_handler_token()) {
        return false;
    }
    const void* identity = holder->GetAlignedPointerFromInternalField(
        1, v8::kEmbedderDataTypeTagDefault);
    v8::Local<v8::Value> label_val = holder->GetInternalField(2).As<v8::Value>();
    if (identity == nullptr || label_val.IsEmpty() || !label_val->IsString()) {
        return false;
    }
    v8::String::Utf8Value utf8(isolate, label_val);
    if (*utf8 == nullptr) return false;
    *out_identity = identity;
    out_label->assign(*utf8, static_cast<std::size_t>(utf8.length()));
    return true;
}

void complete_structure_trap(v8::Isolate* isolate,
    v8::Local<v8::Context> context, AccessTrace* trace, std::uint64_t seq,
    AccessOperation operation, AccessCompletion& completion,
    v8::TryCatch& try_catch, v8::Local<v8::Value> result,
    const v8::FunctionCallbackInfo<v8::Value>& info) {
    const bool caught = try_catch.HasCaught();
    if (seq != 0 && trace != nullptr) {
        try {
            if (caught) {
                completion.outcome = "threw";
                access_capture_exception(isolate, context, try_catch, completion);
            } else {
                completion.outcome = "returned";
                if (operation == AccessOperation::kGet) {
                    completion.value_summary = access_value_summary(isolate, result);
                    completion.value_type = access_host_type(result);
                } else if (operation == AccessOperation::kSet) {
                    if (!result.IsEmpty() && result->IsFalse()) completion.outcome = "rejected";
                } else {
                    completion.return_summary = access_value_summary(isolate, result);
                    completion.return_type = access_host_type(result);
                }
            }
            trace->complete(seq, std::move(completion), result);
        } catch (...) {
            // Best-effort diagnostics must not alter trap results.
        }
    }
    if (caught) {
        try_catch.ReThrow();
        return;
    }
    if (!result.IsEmpty()) {
        info.GetReturnValue().Set(result);
    }
}

// Inspect only real properties on ordinary objects, before dispatch. A
// getter may return undefined or even delete itself, and Proxy prototypes
// must not receive an additional has/getOwnPropertyDescriptor trap.
bool missing_structure_key(v8::Isolate* isolate, v8::Local<v8::Object> object,
                           v8::Local<v8::Name> key) {
    v8::TryCatch diagnostic(isolate);
    auto context = isolate->GetCurrentContext();
    v8::Local<v8::Uint32> index;
    const bool indexed = key->IsString() && key->ToArrayIndex(context).ToLocal(&index);
    for (int depth = 0; depth < 128; ++depth) {
        if (object->IsProxy() || object->HasNamedLookupInterceptor() ||
            object->HasIndexedLookupInterceptor()) return false;
        const auto present = indexed ? object->HasRealIndexedProperty(context, index->Value())
                                     : object->HasRealNamedProperty(context, key);
        if (present.FromMaybe(true)) return false;
        auto parent = object->GetPrototype();
        if (!parent->IsObject()) return parent->IsNull();
        object = parent.As<v8::Object>();
    }
    return false;
}

void returned_structure_get_trap(const v8::FunctionCallbackInfo<v8::Value>& info) {
    auto* isolate = info.GetIsolate();
    auto context = isolate->GetCurrentContext();
    auto fn = info.Data().As<v8::Function>();
    v8::Local<v8::Value> argv[3] = {info[0], info[1], info[2]};
    std::uint64_t seq = 0;
    auto* trace = access_trace_from_isolate(isolate);
    const void* identity = nullptr;
    std::string label;
    if (trace != nullptr && trace->enabled() && info[1]->IsName() &&
        read_returned_structure_meta(isolate, info.This(), &identity, &label)) {
        const std::string member = trace_member_name(isolate, info[1].As<v8::Name>());
        bool suppressed = false;
        if (member == "then") {
            if (auto* store = api_trace_store_from_context(isolate, context)) {
                suppressed = store->consume_promise_then_suppression(identity);
            }
        }
        if (!suppressed && trace->user_entry()) {
            const bool missing = missing_structure_key(isolate, info[0].As<v8::Object>(),
                                                       info[1].As<v8::Name>());
            seq = trace->record(identity, "host_object", label, member,
                                AccessOperation::kGet, missing ? "missing" : "",
                                info[1]->IsSymbol() ? "symbol" : "");
        }
    }
    AccessCompletion completion;
    v8::TryCatch try_catch(isolate);
    v8::Local<v8::Value> result;
    (void)fn->Call(context, v8::Undefined(isolate), 3, argv).ToLocal(&result);
    complete_structure_trap(isolate, context, trace, seq, AccessOperation::kGet,
                            completion, try_catch, result, info);
}

void returned_structure_set_trap(const v8::FunctionCallbackInfo<v8::Value>& info) {
    auto* isolate = info.GetIsolate();
    auto context = isolate->GetCurrentContext();
    auto fn = info.Data().As<v8::Function>();
    v8::Local<v8::Value> argv[4] = {info[0], info[1], info[2], info[3]};
    std::uint64_t seq = 0;
    auto* trace = access_trace_from_isolate(isolate);
    const void* identity = nullptr;
    std::string label;
    AccessCompletion completion;
    if (trace != nullptr && trace->enabled() && info[1]->IsName() &&
        read_returned_structure_meta(isolate, info.This(), &identity, &label)) {
        auto key = info[1].As<v8::Name>();
        const std::string member = trace_member_name(isolate, key);
        bool read_only = false;
        {
            v8::TryCatch diagnostic(isolate);
            auto runtime = access_runtime_scope(isolate);
            read_only = read_only_descriptor(isolate, info[0].As<v8::Object>(), key);
        }
        seq = trace->record(identity, "host_object", label, member,
            read_only ? AccessOperation::kSetAttempt : AccessOperation::kSet,
            read_only ? "read_only" : "", key->IsSymbol() ? "symbol" : "");
        if (seq != 0) {
            try {
                completion.value_summary = access_value_summary(isolate, info[2]);
                completion.value_type = access_host_type(info[2]);
                if (read_only) {
                    completion.outcome = "attempted";
                    trace->complete(seq, std::move(completion));
                    seq = 0;
                }
            } catch (...) {}
        }
    }
    v8::TryCatch try_catch(isolate);
    v8::Local<v8::Value> result;
    (void)fn->Call(context, v8::Undefined(isolate), 4, argv).ToLocal(&result);
    complete_structure_trap(isolate, context, trace, seq, AccessOperation::kSet,
                            completion, try_catch, result, info);
}

void returned_structure_has_trap(const v8::FunctionCallbackInfo<v8::Value>& info) {
    auto* isolate = info.GetIsolate();
    auto context = isolate->GetCurrentContext();
    auto fn = info.Data().As<v8::Function>();
    v8::Local<v8::Value> argv[2] = {info[0], info[1]};
    std::uint64_t seq = 0;
    auto* trace = access_trace_from_isolate(isolate);
    const void* identity = nullptr;
    std::string label;
    if (trace != nullptr && trace->enabled() && info[1]->IsName() &&
        read_returned_structure_meta(isolate, info.This(), &identity, &label)) {
        const std::string member = trace_member_name(isolate, info[1].As<v8::Name>());
        seq = trace->record(identity, "host_object", label, member,
                                AccessOperation::kHas, {}, info[1]->IsSymbol() ? "symbol" : "");
    }
    AccessCompletion completion;
    v8::TryCatch try_catch(isolate);
    v8::Local<v8::Value> result;
    (void)fn->Call(context, v8::Undefined(isolate), 2, argv).ToLocal(&result);
    complete_structure_trap(isolate, context, trace, seq, AccessOperation::kHas,
                            completion, try_catch, result, info);
}

void returned_structure_delete_trap(const v8::FunctionCallbackInfo<v8::Value>& info) {
    auto* isolate = info.GetIsolate();
    auto context = isolate->GetCurrentContext();
    auto fn = info.Data().As<v8::Function>();
    v8::Local<v8::Value> argv[2] = {info[0], info[1]};
    std::uint64_t seq = 0;
    auto* trace = access_trace_from_isolate(isolate);
    const void* identity = nullptr;
    std::string label;
    if (trace != nullptr && trace->enabled() && info[1]->IsName() &&
        read_returned_structure_meta(isolate, info.This(), &identity, &label)) {
        const std::string member = trace_member_name(isolate, info[1].As<v8::Name>());
        seq = trace->record(identity, "host_object", label, member,
                                AccessOperation::kDelete, {}, info[1]->IsSymbol() ? "symbol" : "");
    }
    AccessCompletion completion;
    v8::TryCatch try_catch(isolate);
    v8::Local<v8::Value> result;
    (void)fn->Call(context, v8::Undefined(isolate), 2, argv).ToLocal(&result);
    complete_structure_trap(isolate, context, trace, seq, AccessOperation::kDelete,
                            completion, try_catch, result, info);
}

void returned_structure_own_keys_trap(const v8::FunctionCallbackInfo<v8::Value>& info) {
    auto* isolate = info.GetIsolate();
    auto context = isolate->GetCurrentContext();
    auto fn = info.Data().As<v8::Function>();
    v8::Local<v8::Value> argv[1] = {info[0]};
    std::uint64_t seq = 0;
    auto* trace = access_trace_from_isolate(isolate);
    const void* identity = nullptr;
    std::string label;
    if (trace != nullptr && trace->enabled() &&
        read_returned_structure_meta(isolate, info.This(), &identity, &label)) {
        seq = trace->record(identity, "host_object", label.c_str(),
                            "", AccessOperation::kOwnKeys);
    }
    AccessCompletion completion;
    v8::TryCatch try_catch(isolate);
    v8::Local<v8::Value> result;
    (void)fn->Call(context, v8::Undefined(isolate), 1, argv).ToLocal(&result);
    complete_structure_trap(isolate, context, trace, seq,
                            AccessOperation::kOwnKeys, completion, try_catch,
                            result, info);
}

bool install_returned_structure_handler_proto(v8::Isolate* isolate,
                                              v8::Local<v8::Context> context) {
    v8::Local<v8::Value> reflect_val;
    if (!context->Global()
             ->Get(context, v8::String::NewFromUtf8Literal(isolate, "Reflect"))
             .ToLocal(&reflect_val) ||
        !reflect_val->IsObject()) {
        return false;
    }
    auto reflect = reflect_val.As<v8::Object>();
    auto proto = v8::Object::New(isolate);
    if (!proto->SetPrototype(context, v8::Null(isolate)).FromMaybe(false)) {
        return false;
    }
    const struct {
        const char* trap_name;
        const char* reflect_name;
        v8::FunctionCallback callback;
    } kTraps[] = {
        {"get", "get", &returned_structure_get_trap},
        {"set", "set", &returned_structure_set_trap},
        {"has", "has", &returned_structure_has_trap},
        {"deleteProperty", "deleteProperty", &returned_structure_delete_trap},
        {"ownKeys", "ownKeys", &returned_structure_own_keys_trap},
    };
    for (const auto& entry : kTraps) {
        v8::Local<v8::String> reflect_key, trap_key;
        v8::Local<v8::Value> orig;
        v8::Local<v8::Function> trap_fn;
        if (!v8::String::NewFromUtf8(isolate, entry.reflect_name).ToLocal(&reflect_key) ||
            !v8::String::NewFromUtf8(isolate, entry.trap_name).ToLocal(&trap_key) ||
            !reflect->Get(context, reflect_key).ToLocal(&orig) ||
            !orig->IsFunction() ||
            !v8::Function::New(context, entry.callback, orig, 0,
                               v8::ConstructorBehavior::kThrow)
                 .ToLocal(&trap_fn) ||
            !proto->CreateDataProperty(context, trap_key, trap_fn)
                 .FromMaybe(false)) {
            return false;
        }
    }
    return context->Global()
        ->SetPrivate(context, returned_structure_proto_key(isolate), proto)
        .FromMaybe(false);
}

}  // namespace

std::string trace_member_name(v8::Isolate* isolate, v8::Local<v8::Name> name) {
    if (name->IsSymbol()) {
        // Compare actual symbols. A user Symbol("Symbol.iterator") must not
        // impersonate the engine's well-known iterator key.
        if (name == v8::Symbol::GetIterator(isolate)) return "Symbol.iterator";
        if (name == v8::Symbol::GetAsyncIterator(isolate)) return "Symbol.asyncIterator";
        if (name == v8::Symbol::GetToStringTag(isolate)) return "Symbol.toStringTag";
        if (name == v8::Symbol::GetToPrimitive(isolate)) return "Symbol.toPrimitive";
        if (name == v8::Symbol::GetHasInstance(isolate)) return "Symbol.hasInstance";
        if (name == v8::Symbol::GetIsConcatSpreadable(isolate)) return "Symbol.isConcatSpreadable";
        if (name == v8::Symbol::GetMatch(isolate)) return "Symbol.match";
        if (name == v8::Symbol::GetReplace(isolate)) return "Symbol.replace";
        if (name == v8::Symbol::GetSearch(isolate)) return "Symbol.search";
        if (name == v8::Symbol::GetSplit(isolate)) return "Symbol.split";
        if (name == v8::Symbol::GetUnscopables(isolate)) return "Symbol.unscopables";
        if (name == v8::Symbol::GetDispose(isolate)) return "Symbol.dispose";
        if (name == v8::Symbol::GetAsyncDispose(isolate)) return "Symbol.asyncDispose";
        if (auto* store = api_trace_store_from_context(isolate, isolate->GetCurrentContext())) {
            if (const char* member = store->extra_symbol_name(isolate, name)) return member;
        }
        auto description = name.As<v8::Symbol>()->Description(isolate);
        if (!description->IsString()) return "Symbol()";
        v8::String::Utf8Value text(isolate, description);
        return *text == nullptr ? "Symbol()" : "Symbol(" + std::string(*text, text.length()) + ")";
    }
    v8::String::Utf8Value text(isolate, name.As<v8::String>());
    return *text == nullptr ? std::string() : std::string(*text, text.length());
}

void trace_symbol_lookup(v8::Isolate* isolate, v8::Local<v8::Object> holder,
                         v8::Local<v8::Name> key, AccessOperation operation) {
    auto* trace = access_trace_from_isolate(isolate);
    if (!trace || !trace->enabled() || !trace->user_entry()) return;
    if (operation == AccessOperation::kGetProbe && key == v8::Symbol::GetToStringTag(isolate)) return;
    auto context = isolate->GetCurrentContext();
    v8::TryCatch diagnostic(isolate);
    try {
        const auto target = resolve_native_api_target(isolate, context, holder);
        if (!target.identity) return;
        const auto member = trace_member_name(isolate, key);
        if (operation == AccessOperation::kHas &&
            trace->consume_setter_passthrough(target.identity, member)) return;
        // Observe only provable misses here. Installed native symbols record
        // the actual value at their defining owner. Leave user getters alone.
        for (int depth = 0; depth < 128 && !holder->IsProxy(); ++depth) {
            const auto own = holder->HasRealNamedProperty(context, key);
            if (own.IsNothing()) return;
            auto parent = holder->GetPrototype();
            if (own.FromJust() || !parent->IsObject()) {
                if (operation == AccessOperation::kGetProbe && own.FromJust()) return;
                const auto seq = trace->record(target.identity, target.type, target.label,
                    member, operation, own.FromJust() ? "present" : "missing", "symbol");
                if (seq && operation == AccessOperation::kHas) {
                    AccessCompletion completion;
                    completion.outcome = "returned";
                    completion.return_summary = own.FromJust() ? "boolean:true" : "boolean:false";
                    trace->complete(seq, std::move(completion));
                }
                return;
            }
            holder = parent.As<v8::Object>();
        }
    } catch (...) {
        // A diagnostic failure never changes normal symbol resolution.
    }
}

void trace_read_only_write(v8::Isolate* isolate, v8::Local<v8::Object> holder,
                           v8::Local<v8::Name> key, v8::Local<v8::Value> value,
                           bool known_read_only) {
    auto* trace = access_trace_from_isolate(isolate);
    if (!trace || !trace->enabled() || !trace->user_entry()) return;
    v8::TryCatch diagnostic(isolate);
    try {
        const auto target = resolve_native_api_target(isolate, isolate->GetCurrentContext(), holder);
        if (!target.identity) return;
        auto member = trace_member_name(isolate, key);
        if (key->IsSymbol()) trace->mark_setter_passthrough(target.identity, member);
        if (!known_read_only) {
            auto runtime = access_runtime_scope(isolate);
            if (!read_only_descriptor(isolate, holder, key)) return;
        }
        const auto seq = trace->record(target.identity, target.type, target.label, member,
            AccessOperation::kSetAttempt, "read_only", key->IsSymbol() ? "symbol" : "");
        if (seq) {
            AccessCompletion completion;
            completion.outcome = "attempted";
            completion.value_summary = access_value_summary(isolate, value);
            completion.value_type = access_host_type(value);
            trace->complete(seq, std::move(completion));
        }
    } catch (...) {
        // V8 still decides whether to ignore or reject this write.
    }
}

std::uint64_t rejected_callback_record(v8::Isolate* isolate, const char* owner,
                                       const char* member, AccessOperation operation) {
    auto* trace = access_trace_from_isolate(isolate);
    if (!trace || !trace->enabled()) return 0;
    v8::TryCatch diagnostic(isolate);
    try {
        auto* store = api_trace_store_from_context(isolate, isolate->GetCurrentContext());
        if (store) return trace->record(store->callback_identity(owner), "host_object",
                                        owner, member, operation, "invalid_receiver");
    } catch (...) {}
    return 0;
}

bool install_native_api_trace_store(v8::Isolate* isolate,
    v8::Local<v8::Context> context, std::vector<std::unique_ptr<HostObject>>& owners) {
    auto store = std::make_unique<ApiTraceStoreHost>();
    if (!store->capture_symbols(isolate, context)) return false;
    if (!context->Global()->SetPrivate(context, api_trace_store_key(isolate),
            v8::External::New(isolate, store.get(), v8::kExternalPointerTypeTagDefault)).FromMaybe(false)) return false;
    if (!install_returned_structure_handler_proto(isolate, context)) return false;
    owners.push_back(std::move(store));
    return true;
}

const void* native_api_identity(v8::Isolate* isolate, v8::Local<v8::Object> object) {
    if (object.IsEmpty()) return nullptr;
    // Engine-level target access executes no Proxy traps. CSSStyleDeclaration
    // uses a Proxy facade whose native observation identity is its stable target.
    for (int depth = 0; object->IsProxy() && depth < 100; ++depth) {
        auto target = object.As<v8::Proxy>()->GetTarget();
        if (!target->IsObject()) return nullptr;
        object = target.As<v8::Object>();
    }
    auto context = isolate->GetCurrentContext();
    const auto key = v8::Private::ForApi(isolate,
        v8::String::NewFromUtf8Literal(isolate, "iv8.trace.api-object-identity"));
    v8::Local<v8::Value> token;
    if (!object->GetPrivate(context, key).ToLocal(&token)) return nullptr;
    if (token->IsExternal()) return token.As<v8::External>()->Value(v8::kExternalPointerTypeTagDefault);
    v8::Local<v8::Value> store_value;
    if (!context->Global()->GetPrivate(context, api_trace_store_key(isolate)).ToLocal(&store_value) ||
        !store_value->IsExternal()) return nullptr;
    auto* store = static_cast<ApiTraceStoreHost*>(store_value.As<v8::External>()->Value(v8::kExternalPointerTypeTagDefault));
    const void* identity = nullptr;
    try { identity = store->allocate(); } catch (...) { return nullptr; }
    if (!object->SetPrivate(context, key, v8::External::New(isolate,
            const_cast<void*>(identity), v8::kExternalPointerTypeTagDefault)).FromMaybe(false)) return nullptr;
    return identity;
}

bool register_native_api_object(v8::Isolate* isolate, v8::Local<v8::Context> context,
    v8::Local<v8::Object> object, std::string_view object_type, std::string_view label) {
    if (object.IsEmpty() || object->IsProxy() ||
        object_type.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()) ||
        label.size() > static_cast<std::size_t>(std::numeric_limits<int>::max())) return false;
    if (native_api_identity(isolate, object) == nullptr) return false;
    const auto meta_key = api_object_meta_key(isolate);
    if (object->HasPrivate(context, meta_key).FromMaybe(false)) return true;
    v8::Local<v8::String> type_text, label_text;
    if (!v8::String::NewFromUtf8(isolate, object_type.data(), v8::NewStringType::kNormal,
            static_cast<int>(object_type.size())).ToLocal(&type_text) ||
        !v8::String::NewFromUtf8(isolate, label.data(), v8::NewStringType::kNormal,
            static_cast<int>(label.size())).ToLocal(&label_text)) return false;
    auto meta = v8::Array::New(isolate, 2);
    if (!meta->CreateDataProperty(context, 0, type_text).FromMaybe(false) ||
        !meta->CreateDataProperty(context, 1, label_text).FromMaybe(false)) return false;
    return object->SetPrivate(context, meta_key, meta).FromMaybe(false);
}

std::size_t traced_structure_count(v8::Isolate* isolate, v8::Local<v8::Context> context) {
    auto* store = api_trace_store_from_context(isolate, context);
    return store ? store->structure_count() : 0;
}

v8::Local<v8::Object> trace_returned_structure(v8::Isolate* isolate,
    v8::Local<v8::Context> context, v8::Local<v8::Object> target,
    std::string_view label) {
    auto* trace = access_trace_from_isolate(isolate);
    if (trace == nullptr || !trace->enabled() || target.IsEmpty() ||
        label.empty() ||
        label.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()) ||
        is_traced_returned_structure_proxy(target)) {
        return target;
    }
    v8::TryCatch diagnostic(isolate);
    auto runtime_origin = access_runtime_scope(isolate);
    try {
        v8::Local<v8::Value> store_value, proto_value;
        if (!context->Global()->GetPrivate(context, api_trace_store_key(isolate)).ToLocal(&store_value) ||
            !store_value->IsExternal() ||
            !context->Global()->GetPrivate(context, returned_structure_proto_key(isolate)).ToLocal(&proto_value) ||
            !proto_value->IsObject()) {
            return target;
        }
        auto* store = static_cast<ApiTraceStoreHost*>(
            store_value.As<v8::External>()->Value(v8::kExternalPointerTypeTagDefault));
        if (store == nullptr) return target;
        v8::Local<v8::String> label_text;
        if (!v8::String::NewFromUtf8(isolate, label.data(), v8::NewStringType::kNormal,
                                     static_cast<int>(label.size()))
                 .ToLocal(&label_text)) {
            return target;
        }
        v8::Local<v8::Object> handler;
        if (!store->ensure_handler_template(isolate)->NewInstance(context).ToLocal(&handler) ||
            !handler->SetPrototype(context, proto_value).FromMaybe(false)) {
            return target;
        }
        handler->SetAlignedPointerInInternalField(
            0, returned_structure_handler_token(), v8::kEmbedderDataTypeTagDefault);
        handler->SetAlignedPointerInInternalField(
            1, store->track_structure(isolate, trace, handler), v8::kEmbedderDataTypeTagDefault);
        handler->SetInternalField(2, label_text);
        v8::Local<v8::Proxy> proxy;
        if (v8::Proxy::New(context, target, handler).ToLocal(&proxy)) {
            return proxy;
        }
    } catch (...) {
        // Fallback to raw target if diagnostic allocation fails.
    }
    if (diagnostic.HasCaught()) {
        if (!diagnostic.CanContinue()) diagnostic.ReThrow();
        else diagnostic.Reset();
    }
    return target;
}

v8::Maybe<bool> resolve_host_promise_value(v8::Isolate* isolate,
    v8::Local<v8::Context> context,
    v8::Local<v8::Promise::Resolver> resolver, v8::Local<v8::Value> value) {
    ApiTraceStoreHost* store = nullptr;
    const void* identity = nullptr;
    if (is_traced_returned_structure_proxy(value)) {
        std::string ignored_label;
        if (read_returned_structure_meta(isolate,
                value.As<v8::Proxy>()->GetHandler(), &identity, &ignored_label)) {
            store = api_trace_store_from_context(isolate, context);
        }
    }
    if (store != nullptr && identity != nullptr) {
        store->arm_promise_then_suppression(identity);
    }
    auto result = access_user_operation(isolate, [&] {
        return resolver->Resolve(context, value);
    });
    if (store != nullptr) {
        store->arm_promise_then_suppression(nullptr);
    }
    return result;
}

NativeApiTarget resolve_native_api_target(v8::Isolate* isolate,
    v8::Local<v8::Context> context, v8::Local<v8::Value> target) {
    if (isolate == nullptr || context.IsEmpty() || target.IsEmpty() ||
        !target->IsObject()) {
        return {};
    }
    if (is_traced_returned_structure_proxy(target)) {
        const void* identity = nullptr;
        std::string label;
        if (read_returned_structure_meta(isolate,
                target.As<v8::Proxy>()->GetHandler(), &identity, &label)) {
            return {identity, "host_object", std::move(label)};
        }
        return {};
    }
    if (target->IsProxy()) {
        return {};
    }
    v8::TryCatch diagnostic(isolate);
    auto runtime_origin = access_runtime_scope(isolate);
    NativeApiTarget result;
    try {
        if (HostObject* host = host_object_backing(target)) {
            return {host, host->trace_object_type(), host->trace_label()};
        }
        auto object = target.As<v8::Object>();
        if (object == context->Global()) {
            v8::Local<v8::Value> window_value;
            if (object->GetPrivate(context, v8::Private::ForApi(isolate,
                    v8::String::NewFromUtf8Literal(isolate, "iv8.webidl.window.host")))
                    .ToLocal(&window_value) && window_value->IsExternal()) {
                auto* host = static_cast<HostObject*>(window_value.As<v8::External>()->Value(
                    v8::kExternalPointerTypeTagDefault));
                if (host != nullptr) return {host, "window", "window"};
            }
            return {};
        }
        v8::Local<v8::Value> storage_value;
        if (object->GetPrivate(context, v8::Private::ForApi(isolate,
                v8::String::NewFromUtf8Literal(isolate, "iv8.storage.backing")))
                .ToLocal(&storage_value) && storage_value->IsExternal()) {
            const void* store = storage_value.As<v8::External>()->Value(
                v8::kExternalPointerTypeTagDefault);
            if (store != nullptr) return {store, "storage", "storage"};
        }
        if (object->InternalFieldCount() == 2) {
            const void* binding = object->GetAlignedPointerFromInternalField(
                0, v8::kEmbedderDataTypeTagDefault);
            if (binding != nullptr) {
                const bool all = object->GetInternalField(1).As<v8::Value>()->IsTrue();
                return {binding, "host_object", all ? "HTMLAllCollection" : "HTMLCollection"};
            }
        }
        v8::Local<v8::Value> meta_value;
        if (object->GetPrivate(context, api_object_meta_key(isolate)).ToLocal(&meta_value) &&
            meta_value->IsArray()) {
            auto meta = meta_value.As<v8::Array>();
            v8::Local<v8::Value> type_val, label_val;
            if (meta->Length() >= 2 &&
                meta->Get(context, 0).ToLocal(&type_val) && type_val->IsString() &&
                meta->Get(context, 1).ToLocal(&label_val) && label_val->IsString()) {
                const void* identity = native_api_identity(isolate, object);
                if (identity != nullptr) {
                    v8::String::Utf8Value type_utf8(isolate, type_val);
                    v8::String::Utf8Value label_utf8(isolate, label_val);
                    if (*type_utf8 != nullptr && *label_utf8 != nullptr) {
                        result = {
                            identity,
                            std::string(*type_utf8, static_cast<std::size_t>(type_utf8.length())),
                            std::string(*label_utf8, static_cast<std::size_t>(label_utf8.length())),
                        };
                    }
                }
            }
        }
    } catch (...) {
        result = {};
    }
    if (diagnostic.HasCaught()) {
        if (!diagnostic.CanContinue()) diagnostic.ReThrow();
        else diagnostic.Reset();
        return {};
    }
    return result;
}

std::uint64_t native_api_trace_record(v8::Isolate* isolate, v8::Local<v8::Object> object,
    const char* label, const char* member, AccessOperation operation) {
    auto* trace = access_trace_from_isolate(isolate);
    if (trace == nullptr || !trace->enabled()) return 0;
    // Native entry can receive a user Proxy, including a revoked one. Use
    // the binding identity without unwrapping or classifying the receiver.
    v8::TryCatch diagnostic(isolate);
    if (object->IsProxy()) {
        try {
            auto* store = api_trace_store_from_context(isolate, isolate->GetCurrentContext());
            return store ? trace->record(store->callback_identity(label), "host_object",
                                         label, member, operation) : 0;
        } catch (...) { return 0; }
    }
    const auto* identity = native_api_identity(isolate, object);
    if (diagnostic.HasCaught()) {
        if (!diagnostic.CanContinue()) { diagnostic.ReThrow(); return 0; }
        diagnostic.Reset();
        return 0;
    }
    return identity == nullptr ? 0 : trace->record(identity, "host_object", label, member, operation);
}

NativeApiCallTrace::NativeApiCallTrace(const v8::FunctionCallbackInfo<v8::Value>& info,
    const char* label, const char* member)
    : completion_(info.GetIsolate(), native_api_trace_record(info.GetIsolate(),
        info.This(), label, member, AccessOperation::kCall), info) {
    watch_record(info.GetIsolate(), label, member);
}

NativeApiPropertyTrace::NativeApiPropertyTrace(const v8::FunctionCallbackInfo<v8::Value>& info,
    const char* label, const char* member, AccessOperation operation)
    : completion_(info.GetIsolate(), native_api_trace_record(info.GetIsolate(),
        info.This(), label, member, operation), info, operation) {}

std::uint64_t window_trace_record(v8::Isolate* isolate, const char* member,
                                  AccessOperation operation, const char* resolution) {
    auto* trace = access_trace_from_isolate(isolate);
    if (trace == nullptr || !trace->enabled()) return 0;
    auto context = isolate->GetCurrentContext();
    v8::Local<v8::Value> value;
    if (!context->Global()->GetPrivate(context, v8::Private::ForApi(isolate,
            v8::String::NewFromUtf8Literal(isolate, "iv8.webidl.window.host")))
                .ToLocal(&value) || !value->IsExternal()) return 0;
    auto* host = static_cast<HostObject*>(value.As<v8::External>()->Value(
        v8::kExternalPointerTypeTagDefault));
    return host == nullptr ? 0 : trace->record(host, "window", "window", member, operation, resolution);
}

bool install_traced_window_data_property(v8::Isolate* isolate,
    v8::Local<v8::Context> context, v8::Local<v8::Object> target,
    std::string_view name, v8::Local<v8::Value> value,
    v8::PropertyAttribute attributes) {
    if (target.IsEmpty() || value.IsEmpty() ||
        name.size() > static_cast<std::size_t>(std::numeric_limits<int>::max())) return false;
    v8::Local<v8::String> property;
    if (!v8::String::NewFromUtf8(isolate, name.data(), v8::NewStringType::kNormal,
            static_cast<int>(name.size())).ToLocal(&property)) return false;
    auto data = v8::Array::New(isolate, 1);
    if (!data->CreateDataProperty(context, 0, value).FromMaybe(false)) return false;
    return target->SetNativeDataProperty(context, property, &window_data_getter,
        &window_data_setter, data, attributes).FromMaybe(false);
}

bool install_traced_api_data_property(v8::Isolate* isolate,
    v8::Local<v8::Context> context, v8::Local<v8::Object> target,
    std::string_view name, v8::Local<v8::Value> value, const void* identity,
    std::string_view object_type, std::string_view label, v8::PropertyAttribute attributes,
    bool receiver_identity) {
    if (target.IsEmpty() || value.IsEmpty() ||
        name.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()) ||
        object_type.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()) ||
        label.size() > static_cast<std::size_t>(std::numeric_limits<int>::max())) return false;
    v8::Local<v8::String> key;
    if (!v8::String::NewFromUtf8(isolate, name.data(), v8::NewStringType::kNormal,
            static_cast<int>(name.size())).ToLocal(&key)) return false;
    return install_traced_api_named_data_property(isolate, context, target, key, value,
        identity, object_type, label, attributes, receiver_identity);
}

bool install_traced_api_named_data_property(v8::Isolate* isolate,
    v8::Local<v8::Context> context, v8::Local<v8::Object> target,
    v8::Local<v8::Name> key, v8::Local<v8::Value> value, const void* identity,
    std::string_view object_type, std::string_view label, v8::PropertyAttribute attributes,
    bool receiver_identity) {
    if (target.IsEmpty() || key.IsEmpty() || value.IsEmpty() ||
        object_type.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()) ||
        label.size() > static_cast<std::size_t>(std::numeric_limits<int>::max())) return false;
    if (identity == nullptr) return target->DefineOwnProperty(context, key, value, attributes).FromMaybe(false);
    if (!receiver_identity) {
        (void)register_native_api_object(isolate, context, target, object_type, label);
    }
    v8::Local<v8::String> type_text, label_text;
    if (!v8::String::NewFromUtf8(isolate, object_type.data(), v8::NewStringType::kNormal,
            static_cast<int>(object_type.size())).ToLocal(&type_text) ||
        !v8::String::NewFromUtf8(isolate, label.data(), v8::NewStringType::kNormal,
            static_cast<int>(label.size())).ToLocal(&label_text)) return false;
    auto data = v8::Array::New(isolate, receiver_identity ? 5 : 4);
    if (!data->CreateDataProperty(context, 0, value).FromMaybe(false) ||
        !data->CreateDataProperty(context, 1, v8::External::New(isolate,
            const_cast<void*>(identity), v8::kExternalPointerTypeTagDefault)).FromMaybe(false) ||
        !data->CreateDataProperty(context, 2, type_text).FromMaybe(false) ||
        !data->CreateDataProperty(context, 3, label_text).FromMaybe(false)) return false;
    if (receiver_identity && !data->CreateDataProperty(context, 4, v8::True(isolate)).FromMaybe(false)) return false;
    return target->SetNativeDataProperty(context, key, &window_data_getter,
        &window_data_setter, data, attributes).FromMaybe(false);
}

bool trace_native_api_data_members(v8::Isolate* isolate, v8::Local<v8::Context> context,
    v8::Local<v8::Object> object, const char* label) {
    (void)register_native_api_object(isolate, context, object, "host_object", label);
    v8::Local<v8::Array> names;
    if (!object->GetOwnPropertyNames(context, v8::ALL_PROPERTIES, v8::KeyConversionMode::kConvertToString).ToLocal(&names)) return false;
    for (std::uint32_t index = 0; index < names->Length(); ++index) {
        v8::Local<v8::Value> key_value, descriptor_value;
        if (!names->Get(context, index).ToLocal(&key_value) || !key_value->IsName() ||
            !object->GetOwnPropertyDescriptor(context, key_value.As<v8::Name>()).ToLocal(&descriptor_value)) return false;
        if (!descriptor_value->IsObject()) continue;
        auto descriptor = descriptor_value.As<v8::Object>();
        const auto has_value = descriptor->HasOwnProperty(context,
            v8::String::NewFromUtf8Literal(isolate, "value"));
        if (has_value.IsNothing()) return false;
        if (!has_value.FromJust()) continue;
        v8::Local<v8::Value> value, writable, enumerable, configurable;
        if (!descriptor->Get(context, v8::String::NewFromUtf8Literal(isolate, "value")).ToLocal(&value) ||
            !descriptor->Get(context, v8::String::NewFromUtf8Literal(isolate, "writable")).ToLocal(&writable) ||
            !descriptor->Get(context, v8::String::NewFromUtf8Literal(isolate, "enumerable")).ToLocal(&enumerable) ||
            !descriptor->Get(context, v8::String::NewFromUtf8Literal(isolate, "configurable")).ToLocal(&configurable)) return false;
        if (!configurable->IsTrue()) continue;
        int attributes = v8::None;
        if (!writable->IsTrue()) attributes |= v8::ReadOnly;
        if (!enumerable->IsTrue()) attributes |= v8::DontEnum;
        if (!install_traced_api_named_data_property(isolate, context, object, key_value.As<v8::Name>(), value,
                native_api_identity(isolate, object), "host_object", label,
                static_cast<v8::PropertyAttribute>(attributes), true)) return false;
    }
    return true;
}

bool capture_window_intrinsic_names(v8::Isolate* isolate,
    v8::Local<v8::Context> context) {
    v8::Local<v8::Array> names;
    if (!context->Global()->GetOwnPropertyNames(context).ToLocal(&names)) return false;
    return context->Global()->SetPrivate(context, v8::Private::ForApi(isolate,
        v8::String::NewFromUtf8Literal(isolate, "iv8.trace.intrinsic-global-names")), names).FromMaybe(false);
}

bool install_window_public_data_tracing(v8::Isolate* isolate,
    v8::Local<v8::Context> context) {
    v8::Local<v8::Value> original;
    if (!context->Global()->GetPrivate(context, v8::Private::ForApi(isolate,
            v8::String::NewFromUtf8Literal(isolate, "iv8.trace.intrinsic-global-names")))
            .ToLocal(&original) || !original->IsArray()) return false;
    auto intrinsic_names = v8::Set::New(isolate);
    auto initial = original.As<v8::Array>();
    for (std::uint32_t index = 0; index < initial->Length(); ++index) {
        v8::Local<v8::Value> name;
        if (!initial->Get(context, index).ToLocal(&name) ||
            !intrinsic_names->Add(context, name).ToLocal(&intrinsic_names)) return false;
    }
    v8::Local<v8::Array> names;
    if (!context->Global()->GetOwnPropertyNames(context).ToLocal(&names)) return false;
    for (std::uint32_t index = 0; index < names->Length(); ++index) {
        v8::Local<v8::Value> name;
        if (!names->Get(context, index).ToLocal(&name) || !name->IsString()) return false;
        const auto intrinsic = intrinsic_names->Has(context, name);
        if (intrinsic.IsNothing()) return false;
        if (intrinsic.FromJust()) continue;
        v8::String::Utf8Value text(isolate, name);
        if (*text == nullptr) return false;
        const std::string member(*text, static_cast<std::size_t>(text.length()));
        if (member == "hostProbe" || member.starts_with("__iv8")) continue;
        // These native data properties already trace through live PageState
        // getters/setters. A descriptor exposes their current value, but
        // replacing that value would lose coercion, persistence or alias state.
        if (member == "name" || member == "status" || member == "parent" ||
            member == "frames" || member == "opener") continue;
        v8::Local<v8::Value> descriptor_value;
        if (!context->Global()->GetOwnPropertyDescriptor(context, name.As<v8::String>())
                .ToLocal(&descriptor_value) || !descriptor_value->IsObject()) return false;
        auto descriptor = descriptor_value.As<v8::Object>();
        const auto has_value = descriptor->HasOwnProperty(context,
            v8::String::NewFromUtf8Literal(isolate, "value"));
        if (has_value.IsNothing()) return false;
        if (!has_value.FromJust()) continue;
        v8::Local<v8::Value> value, configurable, enumerable, writable;
        if (!descriptor->Get(context, v8::String::NewFromUtf8Literal(isolate, "value")).ToLocal(&value) ||
            !descriptor->Get(context, v8::String::NewFromUtf8Literal(isolate, "configurable")).ToLocal(&configurable) ||
            !descriptor->Get(context, v8::String::NewFromUtf8Literal(isolate, "enumerable")).ToLocal(&enumerable) ||
            !descriptor->Get(context, v8::String::NewFromUtf8Literal(isolate, "writable")).ToLocal(&writable)) return false;
        // These templates install public data methods outside the generic
        // HostObject registry. Preserve the exact function/prototype objects.
        if (value->IsFunction() && (member == "Event" || member == "UIEvent" || member == "CustomEvent" ||
                member == "MouseEvent" || member == "KeyboardEvent" || member == "FocusEvent" ||
                member == "MessageEvent" || member == "TextEncoder" || member == "TextDecoder" ||
                member == "URL" || member == "URLSearchParams" || member == "Blob" || member == "File" ||
                member == "FileReader" || member == "MutationObserver")) {
            (void)register_native_api_object(isolate, context, value.As<v8::Object>(), "host_object", member);
            v8::Local<v8::Value> prototype;
            if (!value.As<v8::Function>()->Get(context,
                    v8::String::NewFromUtf8Literal(isolate, "prototype")).ToLocal(&prototype)) return false;
            if (prototype->IsObject() && !trace_native_api_data_members(isolate, context,
                    prototype.As<v8::Object>(), (member + ".prototype").c_str())) return false;
        }
        if (!configurable->IsTrue()) continue; // Immutable roots are instrumented at creation.
        int attributes = v8::None;
        if (!enumerable->IsTrue()) attributes |= v8::DontEnum;
        if (!writable->IsTrue()) attributes |= v8::ReadOnly;
        if (!install_traced_window_data_property(isolate, context, context->Global(), member,
                value, static_cast<v8::PropertyAttribute>(attributes))) return false;
    }
    return true;
}

}  // namespace iv8::browser
