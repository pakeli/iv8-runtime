#include "performance_observer.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "iv8/access_origin.h"
#include "iv8/access_summary.h"
#include "iv8/web_method.h"
#include "../internal/web_idl_primitive.h"
#include "../window/window_error_support.h"
#include "../window/window_trace_support.h"
#include "dom_exception.h"

namespace iv8::browser {
namespace {

v8::Local<v8::Private> observer_slot(v8::Isolate* isolate, const char* name) {
    return v8::Private::ForApi(isolate, v8_string(isolate, name).As<v8::String>());
}

bool type_error(v8::Isolate* isolate, const std::string& message) {
    isolate->ThrowException(v8::Exception::TypeError(v8_string(isolate, message).As<v8::String>()));
    return false;
}

v8::MaybeLocal<v8::Value> user_get(v8::Isolate* isolate,
    v8::Local<v8::Context> context, v8::Local<v8::Object> object,
    v8::Local<v8::Value> key) {
    return access_user_operation(isolate, [&] { return object->Get(context, key); });
}

v8::MaybeLocal<v8::Value> user_call(v8::Isolate* isolate,
    v8::Local<v8::Context> context, v8::Local<v8::Value> function,
    v8::Local<v8::Value> receiver) {
    if (!function->IsObject() || !function.As<v8::Object>()->IsCallable()) return {};
    return access_user_operation(isolate, [&] {
        return function.As<v8::Object>()->CallAsFunction(context, receiver, 0, nullptr);
    });
}

bool supported(const std::string& type) {
    return type == "mark" || type == "measure";
}

// Web IDL sequence conversion must consume the user's iterator, not Array
// indexing. Keep conversion side effects and original thrown values intact.
bool entry_types(v8::Isolate* isolate, v8::Local<v8::Context> context,
    v8::Local<v8::Value> value, const std::string& prefix,
    std::vector<std::string>* result) {
    if (!value->IsObject()) {
        return type_error(isolate, prefix + "The provided value cannot be converted to a sequence.");
    }
    v8::Local<v8::Value> iterator_fn, iterator, next;
    if (!user_get(isolate, context, value.As<v8::Object>(), v8::Symbol::GetIterator(isolate))
            .ToLocal(&iterator_fn)) return false;
    if (!iterator_fn->IsObject() || !iterator_fn.As<v8::Object>()->IsCallable()) {
        return type_error(isolate, prefix + "The object must have a callable @@iterator property.");
    }
    if (!user_call(isolate, context, iterator_fn, value).ToLocal(&iterator)) return false;
    if (!iterator->IsObject()) return type_error(isolate, prefix + "Iterator object must be an object.");
    if (!user_get(isolate, context, iterator.As<v8::Object>(), v8_string(isolate, "next"))
            .ToLocal(&next)) return false;
    for (;;) {
        v8::Local<v8::Value> step, done, item;
        if (!user_call(isolate, context, next, iterator).ToLocal(&step)) {
            if (!next->IsObject() || !next.As<v8::Object>()->IsCallable()) {
                type_error(isolate, prefix + "Expected next() function on iterator.");
            }
            return false;
        }
        if (!step->IsObject()) return type_error(isolate, prefix + "Expected iterator.next() to return an Object.");
        if (!user_get(isolate, context, step.As<v8::Object>(), v8_string(isolate, "done"))
                .ToLocal(&done)) return false;
        if (done->BooleanValue(isolate)) return true;
        if (!user_get(isolate, context, step.As<v8::Object>(), v8_string(isolate, "value"))
                .ToLocal(&item)) return false;
        std::string type;
        if (!web_idl_dom_string(isolate, context, item, prefix, &type)) return false;
        result->push_back(std::move(type));
    }
}

struct EntryMetadata {
    std::string name;
    std::string type;
    double start_time;
};

class EntryListHost : public HostObject {
public:
    std::vector<EntryMetadata> entries;
    std::string global_name() const override { return {}; }
    std::string prototype_key() const override { return "PerformanceObserverEntryList"; }
    std::string trace_label() const override { return "PerformanceObserverEntryList"; }
    std::vector<std::string> property_names() const override { return {}; }
    std::vector<std::string> method_names() const override {
        return {"getEntries", "getEntriesByName", "getEntriesByType"};
    }
    v8::Local<v8::Value> get_property(v8::Isolate* isolate,
        v8::Local<v8::Context>, const std::string&) override { return v8::Undefined(isolate); }
    v8::Local<v8::Value> call_method(v8::Isolate* isolate,
        v8::Local<v8::Context> context, const std::string& method,
        const v8::FunctionCallbackInfo<v8::Value>& args) override {
        const std::string prefix = "Failed to execute '" + method + "' on 'PerformanceObserverEntryList': ";
        std::string name, type;
        const bool has_name = method == "getEntriesByName";
        bool has_type = method == "getEntriesByType";
        if ((has_name || has_type) && args.Length() == 0) {
            type_error(isolate, prefix + "1 argument required, but only 0 present.");
            return v8::Undefined(isolate);
        }
        if (has_name && !web_idl_dom_string(isolate, context, args[0], prefix, &name)) return v8::Undefined(isolate);
        if (has_type && !web_idl_dom_string(isolate, context, args[0], prefix, &type)) return v8::Undefined(isolate);
        if (has_name && args.Length() > 1 && !args[1]->IsUndefined()) {
            has_type = true;
            if (!web_idl_dom_string(isolate, context, args[1], prefix, &type)) return v8::Undefined(isolate);
        }
        std::vector<std::size_t> indices;
        for (std::size_t index = 0; index < entries.size(); ++index) {
            if ((!has_name || entries[index].name == name) &&
                (!has_type || entries[index].type == type)) indices.push_back(index);
        }
        std::stable_sort(indices.begin(), indices.end(), [&](auto left, auto right) {
            return entries[left].start_time < entries[right].start_time;
        });
        v8::Local<v8::Value> values;
        if (!args.This()->GetPrivate(context, observer_slot(isolate, "iv8.perfObserver.entries"))
                .ToLocal(&values) || !values->IsArray()) return v8::Undefined(isolate);
        auto out = v8::Array::New(isolate, static_cast<int>(indices.size()));
        for (std::uint32_t index = 0; index < indices.size(); ++index) {
            v8::Local<v8::Value> entry;
            if (!values.As<v8::Array>()->Get(context, static_cast<std::uint32_t>(indices[index])).ToLocal(&entry) ||
                !out->CreateDataProperty(context, index, entry).FromMaybe(false)) return v8::Undefined(isolate);
        }
        return trace_returned_structure(
            isolate, context, out, "PerformanceObserverEntryList.entries");
    }
};

class ObserverHost : public HostObject {
public:
    ObserverHost(PageState* owner, PerformanceStore* store) : owner_(owner), store_(store) {}
    std::string global_name() const override { return {}; }
    std::string prototype_key() const override { return "PerformanceObserver"; }
    std::string trace_label() const override { return "PerformanceObserver"; }
    std::vector<std::string> property_names() const override { return {}; }
    std::vector<std::string> method_names() const override { return {"disconnect", "observe", "takeRecords"}; }
    v8::Local<v8::Value> get_property(v8::Isolate* isolate,
        v8::Local<v8::Context>, const std::string&) override { return v8::Undefined(isolate); }
    void release_v8_handles() noexcept override { buffer_.clear(); }
    v8::Local<v8::Value> call_method(v8::Isolate* isolate,
        v8::Local<v8::Context> context, const std::string& name,
        const v8::FunctionCallbackInfo<v8::Value>& args) override;

    bool accepts(const std::string& type) const {
        return std::find(types_.begin(), types_.end(), type) != types_.end();
    }
    void enqueue(v8::Isolate* isolate, const PerformanceEntryRecord& entry) {
        PerformanceEntryRecord copy;
        copy.name = entry.name; copy.entry_type = entry.entry_type;
        copy.start_time = entry.start_time; copy.duration = entry.duration;
        copy.wrapper.Reset(isolate, entry.wrapper.Get(isolate));
        buffer_.push_back(std::move(copy));
    }
    void deliver(v8::Isolate* isolate, v8::Local<v8::Context> context,
        v8::Local<v8::Object> wrapper);
    PerformanceStore* store() const { return store_; }

private:
    PageState* owner_;
    PerformanceStore* store_;
    enum class Mode { Unset, Single, Multiple } mode_ = Mode::Unset;
    std::vector<std::string> types_;
    std::vector<PerformanceEntryRecord> buffer_;
    bool requires_dropped_entries_ = false;
};

ObserverHost* as_observer(v8::Local<v8::Value> wrapper) {
    auto* host = host_object_backing(wrapper);
    return host != nullptr && host->prototype_key() == "PerformanceObserver"
        ? static_cast<ObserverHost*>(host) : nullptr;
}

void delivery_task(const v8::FunctionCallbackInfo<v8::Value>& args) {
    auto isolate = args.GetIsolate();
    auto context = isolate->GetCurrentContext();
    auto* first = as_observer(args.Data());
    if (first == nullptr) return;
    auto* store = first->store();
    store->observer_task_queued = false;
    // Strong local handles keep this snapshot alive across disconnect(), GC,
    // and observers registered by another callback during this delivery.
    std::vector<v8::Local<v8::Object>> snapshot;
    for (const auto& observer : store->observers) snapshot.push_back(observer.Get(isolate));
    for (auto wrapper : snapshot) {
        auto* observer = as_observer(wrapper);
        if (observer != nullptr) observer->deliver(isolate, context, wrapper);
        if (isolate->IsExecutionTerminating()) return;
    }
}

void queue_delivery(v8::Isolate* isolate, v8::Local<v8::Context> context,
    PerformanceStore* store, v8::Local<v8::Object> wrapper) {
    if (store->observer_task_queued) return;
    auto* state = state_from_isolate(isolate);
    if (state == nullptr) return;
    v8::Local<v8::Function> callback;
    if (!v8::Function::New(context, &delivery_task, wrapper, 0,
            v8::ConstructorBehavior::kThrow).ToLocal(&callback)) return;
    store->observer_task_queued = true;
    // A low-priority native task, never a synchronous callback or microtask.
    state->register_timer(callback, 0, false, false, 5);
}

v8::Local<v8::Value> ObserverHost::call_method(v8::Isolate* isolate,
    v8::Local<v8::Context> context, const std::string& method,
    const v8::FunctionCallbackInfo<v8::Value>& args) {
    if (method == "disconnect") {
        std::erase_if(store_->observers, [&](const auto& item) {
            return item.Get(isolate)->StrictEquals(args.This());
        });
        types_.clear(); buffer_.clear();
        return v8::Undefined(isolate);
    }
    if (method == "takeRecords") {
        auto out = v8::Array::New(isolate, static_cast<int>(buffer_.size()));
        for (std::uint32_t index = 0; index < buffer_.size(); ++index) {
            if (!out->CreateDataProperty(context, index, buffer_[index].wrapper.Get(isolate)).FromMaybe(false)) {
                return v8::Undefined(isolate);
            }
        }
        buffer_.clear();
        return trace_returned_structure(
            isolate, context, out, "PerformanceObserver.records");
    }
    const std::string prefix = "Failed to execute 'observe' on 'PerformanceObserver': ";
    v8::Local<v8::Value> options = args.Length() ? args[0] : v8::Undefined(isolate).As<v8::Value>();
    if (!options->IsNullOrUndefined() && !options->IsObject()) {
        type_error(isolate, prefix + "The provided value is not of type 'PerformanceObserverInit'.");
        return v8::Undefined(isolate);
    }
    bool buffered = false;
    bool has_types = false, has_type = false;
    std::string type;
    std::vector<std::string> requested;
    if (options->IsObject()) {
        auto object = options.As<v8::Object>();
        v8::Local<v8::Value> value;
        if (!user_get(isolate, context, object, v8_string(isolate, "buffered")).ToLocal(&value)) return v8::Undefined(isolate);
        buffered = value->BooleanValue(isolate);
        if (!user_get(isolate, context, object, v8_string(isolate, "durationThreshold")).ToLocal(&value)) return v8::Undefined(isolate);
        if (!value->IsUndefined()) {
            double threshold;
            if (!access_user_operation(isolate, [&] { return value->NumberValue(context); }).To(&threshold)) return v8::Undefined(isolate);
            if (!std::isfinite(threshold)) {
                type_error(isolate, prefix + "Failed to read the 'durationThreshold' property from 'PerformanceObserverInit': The provided double value is non-finite.");
                return v8::Undefined(isolate);
            }
        }
        if (!user_get(isolate, context, object, v8_string(isolate, "entryTypes")).ToLocal(&value)) return v8::Undefined(isolate);
        has_types = !value->IsUndefined();
        if (has_types && !entry_types(isolate, context, value,
                prefix + "Failed to read the 'entryTypes' property from 'PerformanceObserverInit': ", &requested)) return v8::Undefined(isolate);
        if (!user_get(isolate, context, object, v8_string(isolate, "type")).ToLocal(&value)) return v8::Undefined(isolate);
        has_type = !value->IsUndefined();
        if (has_type && !web_idl_dom_string(isolate, context, value,
                prefix + "Failed to read the 'type' property from 'PerformanceObserverInit': ", &type)) return v8::Undefined(isolate);
    }
    if (has_types == has_type) {
        type_error(isolate, prefix + (has_types
            ? "An observe() call must not include both entryTypes and type arguments."
            : "An observe() call must include either entryTypes or type arguments."));
        return v8::Undefined(isolate);
    }
    const auto next_mode = has_types ? Mode::Multiple : Mode::Single;
    if (mode_ != Mode::Unset && mode_ != next_mode) {
        const std::string previous = mode_ == Mode::Single ? "type" : "entryTypes";
        const std::string next = has_types ? "entryTypes" : "type";
        isolate->ThrowException(make_dom_exception(isolate, context, owner_, "InvalidModificationError",
            prefix + "This PerformanceObserver has performed observe({" + previous +
            ":...}, therefore it cannot perform observe({" + next + ":...})"));
        return v8::Undefined(isolate);
    }
    mode_ = next_mode;
    if (has_types) {
        std::erase_if(requested, [](const auto& item) { return !supported(item); });
        if (requested.empty()) return v8::Undefined(isolate);
        types_ = std::move(requested);
    } else {
        if (!supported(type)) return v8::Undefined(isolate);
        if (!accepts(type)) types_.push_back(type);
    }
    bool registered = false;
    for (const auto& item : store_->observers) registered |= item.Get(isolate)->StrictEquals(args.This());
    if (!registered) store_->observers.emplace_back(isolate, args.This());
    requires_dropped_entries_ = true;
    if (has_type && buffered) {
        for (const auto& entry : store_->entries) if (entry.entry_type == type) enqueue(isolate, entry);
        queue_delivery(isolate, context, store_, args.This());
    }
    return v8::Undefined(isolate);
}

void ObserverHost::deliver(v8::Isolate* isolate, v8::Local<v8::Context> context,
    v8::Local<v8::Object> wrapper) {
    if (buffer_.empty()) return;
    auto buffer = std::move(buffer_);
    buffer_.clear();
    auto list_host = std::make_unique<EntryListHost>();
    auto values = v8::Array::New(isolate, static_cast<int>(buffer.size()));
    for (std::uint32_t index = 0; index < buffer.size(); ++index) {
        const auto& entry = buffer[index];
        list_host->entries.push_back({entry.name, entry.entry_type, entry.start_time});
        if (!values->CreateDataProperty(context, index, entry.wrapper.Get(isolate)).FromMaybe(false)) return;
    }
    auto list = owner_->adopt_ephemeral_host_object(isolate, context, std::move(list_host));
    if (!list->SetPrivate(context, observer_slot(isolate, "iv8.perfObserver.entries"), values).FromMaybe(false)) return;
    auto options = v8::Object::New(isolate);
    if (requires_dropped_entries_) {
        if (!options->CreateDataProperty(context, v8_string(isolate, "droppedEntriesCount").As<v8::Name>(), v8::Integer::New(isolate, 0)).FromMaybe(false)) return;
        requires_dropped_entries_ = false;
    }
    auto traced_options = trace_returned_structure(
        isolate, context, options, "PerformanceObserverCallbackOptions");
    v8::Local<v8::Value> callback;
    if (!wrapper->GetPrivate(context, observer_slot(isolate, "iv8.perfObserver.callback")).ToLocal(&callback)) return;
    v8::Local<v8::Value> args[] = {list, wrapper, traced_options};
    v8::TryCatch caught(isolate);
    v8::Local<v8::Value> ignored;
    if (!access_user_operation(isolate, [&] {
            return callback.As<v8::Object>()->CallAsFunction(context, wrapper, 3, args);
        }).ToLocal(&ignored)) {
        if (!caught.CanContinue()) { caught.ReThrow(); return; }
        auto exception = caught.Exception();
        if (auto* state = state_from_isolate(isolate)) state->record_async_error(isolate, context, caught, "performance_observer");
        caught.Reset();
        report_window_exception(isolate, context, exception);
    }
}

void supported_types_getter(const v8::FunctionCallbackInfo<v8::Value>& args) {
    auto isolate = args.GetIsolate();
    auto context = isolate->GetCurrentContext();
    auto raw = args.Data().As<v8::Object>();
    const auto sequence = native_api_trace_record(isolate, raw,
        "PerformanceObserver", "supportedEntryTypes", AccessOperation::kGet);
    AccessCallCompletion completion(isolate, sequence, args);
    auto* trace = access_trace_from_isolate(isolate);
    if (trace != nullptr && trace->enabled()) {
        auto cache_slot = observer_slot(isolate, "iv8.perfObserver.tracedSupportedTypes");
        v8::Local<v8::Value> cached;
        if (!raw->GetPrivate(context, cache_slot).ToLocal(&cached) || !cached->IsObject()) {
            cached = trace_returned_structure(
                isolate, context, raw, "PerformanceObserver.supportedEntryTypes");
            (void)raw->SetPrivate(context, cache_slot, cached);
        }
        args.GetReturnValue().Set(cached);
        return;
    }
    args.GetReturnValue().Set(raw);
}

bool order_constructor_last(v8::Isolate* isolate, v8::Local<v8::Context> context,
    v8::Local<v8::Object> prototype, const char* name) {
    auto key = v8_string(isolate, "constructor");
    v8::Local<v8::Value> constructor;
    if (!prototype->Get(context, key).ToLocal(&constructor) ||
        !prototype->Delete(context, key).FromMaybe(false)) return false;
    return install_traced_api_data_property(isolate, context, prototype, "constructor", constructor,
        native_api_identity(isolate, prototype), "host_object", std::string(name) + ".prototype", v8::DontEnum);
}

}  // namespace

v8::Local<v8::Value> construct_performance_observer(v8::Isolate* isolate,
    v8::Local<v8::Context> context, PageState* owner, PerformanceStore* store,
    v8::Local<v8::Array> arguments) {
    const std::string prefix = "Failed to construct 'PerformanceObserver': ";
    if (!arguments->Length()) {
        type_error(isolate, prefix + "1 argument required, but only 0 present.");
        return v8::Undefined(isolate);
    }
    v8::Local<v8::Value> callback;
    if (!arguments->Get(context, 0).ToLocal(&callback)) return v8::Undefined(isolate);
    if (!callback->IsObject() || !callback.As<v8::Object>()->IsCallable()) {
        type_error(isolate, prefix + "parameter 1 is not of type 'Function'.");
        return v8::Undefined(isolate);
    }
    auto wrapper = owner->adopt_ephemeral_host_object(isolate, context,
        std::make_unique<ObserverHost>(owner, store));
    // Callback cycles live entirely in V8; disconnected observers can be GC'd.
    if (!wrapper->SetPrivate(context, observer_slot(isolate, "iv8.perfObserver.callback"), callback).FromMaybe(false)) return v8::Undefined(isolate);
    return wrapper;
}

void notify_performance_observers(v8::Isolate* isolate,
    v8::Local<v8::Context> context, PerformanceStore* store,
    const PerformanceEntryRecord& entry) {
    for (const auto& registered : store->observers) {
        auto wrapper = registered.Get(isolate);
        auto* observer = as_observer(wrapper);
        if (observer != nullptr && observer->accepts(entry.entry_type)) {
            observer->enqueue(isolate, entry);
            queue_delivery(isolate, context, store, wrapper);
        }
    }
}

bool install_performance_observer_interfaces(v8::Isolate* isolate,
    v8::Local<v8::Context> context, PageState* owner, PerformanceStore* store) {
    ObserverHost observer(owner, store);
    EntryListHost list;
    for (HostObject* host : {static_cast<HostObject*>(&observer), static_cast<HostObject*>(&list)}) {
        if (!install_host_interface(isolate, context, host)) return false;
        auto prototype = web_interface_prototype(isolate, context, host->prototype_key());
        if (prototype.IsEmpty() || !order_constructor_last(isolate, context, prototype, host->prototype_key().c_str())) return false;
    }
    auto prototype = web_interface_prototype(isolate, context, "PerformanceObserver");
    v8::Local<v8::Value> constructor;
    if (!prototype->Get(context, v8_string(isolate, "constructor")).ToLocal(&constructor)) return false;
    auto supported_types = v8::Array::New(isolate, 2);
    if (!supported_types->CreateDataProperty(context, 0, v8_string(isolate, "mark")).FromMaybe(false) ||
        !supported_types->CreateDataProperty(context, 1, v8_string(isolate, "measure")).FromMaybe(false) ||
        !supported_types->SetIntegrityLevel(context, v8::IntegrityLevel::kFrozen).FromMaybe(false)) return false;
    v8::Local<v8::Function> getter;
    if (!make_web_method(isolate, context, "get supportedEntryTypes", 0,
            &supported_types_getter, supported_types).ToLocal(&getter)) return false;
    v8::PropertyDescriptor descriptor(getter, v8::Undefined(isolate));
    descriptor.set_enumerable(true); descriptor.set_configurable(true);
    return constructor.As<v8::Object>()->DefineProperty(context,
        v8_string(isolate, "supportedEntryTypes").As<v8::Name>(), descriptor).FromMaybe(false);
}

}  // namespace iv8::browser
