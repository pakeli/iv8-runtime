#include "iv8/context_host.h"

#include <algorithm>
#include <cstdint>
#include <string>
#include <utility>

#include "iv8/access_trace.h"
#include "iv8/access_origin.h"
#include "iv8/engine_runtime.h"
#include "iv8/js_exception.h"
#include "iv8/js_value.h"
#include "iv8/value_converter.h"
#include "iv8/watch_registry.h"
#include "browser/event_loop.h"

namespace py = pybind11;

namespace iv8 {

namespace {

void async_message_listener(v8::Local<v8::Message> message, v8::Local<v8::Value> exception) {
    auto isolate = v8::Isolate::GetCurrent();
    auto state = static_cast<ContextState*>(isolate->GetData(kIsolateStateSlot));
    if (state != nullptr) state->observe_async_message(message, exception);
}

void promise_rejection_listener(v8::PromiseRejectMessage message) {
    auto isolate = v8::Isolate::GetCurrent();
    auto state = static_cast<ContextState*>(isolate->GetData(kIsolateStateSlot));
    if (state != nullptr) state->observe_promise_rejection(message);
}

}  // namespace

OperationScope::OperationScope(ContextState& state)
    : lock_(state.op_mutex_, std::try_to_lock) {
    if (!lock_.owns_lock()) {
        throw ContextBusyError();
    }
    if (state.disposed_.load(std::memory_order_acquire)) {
        throw ContextDisposedError();  // lock_ releases via its destructor
    }
}

ContextState::ContextState(GlobalTemplateFactory global_template) {
    EngineRuntime::ensure_initialized();
    isolate_host_ = std::make_unique<IsolateHost>();

    v8::Isolate* isolate = isolate_host_->isolate();
    // Let host callbacks (setTimeout etc.) recover this ContextState, and make
    // microtasks (jobs) run only on an explicit pump (run_jobs), never
    // automatically — M2-4 is manual-pump only.
    isolate->SetData(kIsolateStateSlot, this);
    isolate->SetMicrotasksPolicy(v8::MicrotasksPolicy::kExplicit);
    v8::Isolate::Scope isolate_scope(isolate);
    v8::HandleScope handle_scope(isolate);
    auto local = global_template == nullptr ? v8::Context::New(isolate) :
        v8::Context::New(isolate, nullptr, global_template(isolate));
    context_.Reset(isolate, local);
    // Listener installation can allocate V8 handles: enter the isolate and
    // HandleScope first, just like every other V8 registration operation.
    isolate->AddMessageListener(&async_message_listener);
    isolate->SetPromiseRejectCallback(&promise_rejection_listener);
}

ContextState::~ContextState() { teardown(); }

void ContextState::dispose() {
    std::unique_lock<std::mutex> lock(op_mutex_, std::try_to_lock);
    if (!lock.owns_lock()) {
        throw ContextBusyError();
    }
    teardown();
}

void ContextState::teardown() noexcept {
    // Idempotent: only the first caller performs the teardown.
    if (disposed_.exchange(true, std::memory_order_acq_rel)) {
        return;
    }
    // 1. reset and clear all outstanding JSValue handles (isolate still alive)
    {
        std::lock_guard<std::mutex> table_lock(table_mutex_);
        for (auto& entry : values_) {
            entry.second.Reset();
        }
        values_.clear();
    }
    // Destroy all Page queues now. Their v8::Global callbacks must be released
    // before host objects, the persistent context and the isolate.
    event_loop_.reset();
    // 1c. M3-3: release host-object V8 handles (event listeners) while the isolate
    // is still alive — same ordering requirement as the timer handles above.
    if (on_teardown_) {
        try {
            on_teardown_();
        } catch (...) {
            // teardown() is noexcept; a hook failure must not block isolate cleanup.
        }
    }
    async_errors_.clear();
    // 2. reset the persistent context, 3. dispose isolate + 4. release allocator
    context_.Reset();
    isolate_host_.reset();
}

std::string ContextState::version() {
    OperationScope guard(*this);
    return EngineRuntime::runtime_version();
}

void ContextState::with_scope(
    const std::function<void(v8::Isolate*, v8::Local<v8::Context>)>& fn) {
    OperationScope guard(*this);
    v8::Isolate* isolate = isolate_host_->isolate();
    v8::Locker locker(isolate);
    v8::Isolate::Scope isolate_scope(isolate);
    v8::HandleScope handle_scope(isolate);
    v8::Local<v8::Context> context = context_.Get(isolate);
    v8::Context::Scope context_scope(context);
    fn(isolate, context);
}

void ContextState::install_event_loop() {
    OperationScope guard(*this);
    if (event_loop_) {
        throw std::logic_error("Page event loop is already installed");
    }
    event_loop_ = std::make_unique<browser::EventLoop>(*this, isolate_host_->isolate());
}

browser::EventLoop& ContextState::page_loop() const {
    if (!event_loop_) {
        throw std::logic_error("Page event loop is not installed");
    }
    return *event_loop_;
}

std::int64_t ContextState::register_timer(v8::Local<v8::Function> callback,
                                          std::int32_t delay, bool repeating,
                                          bool user_cancelable,
                                          int priority_rank) {
    return page_loop().register_timer(callback, delay, repeating,
                                       user_cancelable, priority_rank);
}

void ContextState::clear_timer(std::int64_t id) {
    page_loop().clear_timer(id);
}

void ContextState::clear_internal_timer(std::int64_t id) {
    page_loop().clear_internal_timer(id);
}

void ContextState::update_internal_timer_priority(std::int64_t id,
                                                  int priority_rank) {
    page_loop().update_internal_timer_priority(id, priority_rank);
}

std::int64_t ContextState::register_animation_frame(
    v8::Local<v8::Function> callback) {
    return page_loop().register_animation_frame(callback);
}

void ContextState::cancel_animation_frame(std::int64_t handle) {
    page_loop().cancel_animation_frame(handle);
}

std::int64_t ContextState::register_idle_callback(v8::Local<v8::Function> callback,
                                                  std::int32_t timeout) {
    return page_loop().register_idle_callback(callback, timeout);
}

void ContextState::cancel_idle_callback(std::int64_t handle) {
    page_loop().cancel_idle_callback(handle);
}

std::int64_t ContextState::event_loop_time_ms() const {
    return page_loop().time_ms();
}

void ContextState::run_timers() {
    with_scope([this](v8::Isolate*, v8::Local<v8::Context> context) {
        page_loop().run_timers(context);
    });
}

void ContextState::run_jobs() {
    with_scope([this](v8::Isolate*, v8::Local<v8::Context>) {
        drain_microtasks_locked();
    });
}

void ContextState::drain_microtasks_locked() {
    v8::Isolate* isolate = isolate_host_->isolate();
    py::gil_scoped_release release_gil;
    auto user_origin = access_user_scope(isolate);
    isolate->PerformMicrotaskCheckpoint();
}

void ContextState::run_animation_frame() {
    with_scope([this](v8::Isolate*, v8::Local<v8::Context> context) {
        page_loop().run_animation_frame(context);
    });
}

void ContextState::run_idle_callbacks() {
    with_scope([this](v8::Isolate*, v8::Local<v8::Context> context) {
        page_loop().run_idle_callbacks(context);
    });
}

bool ContextState::tick() {
    bool ran = false;
    with_scope([&](v8::Isolate*, v8::Local<v8::Context> context) {
        ran = page_loop().tick(context);
    });
    return ran;
}

bool ContextState::advance(std::int64_t ms, std::uint32_t max_steps) {
    bool complete = false;
    with_scope([&](v8::Isolate*, v8::Local<v8::Context> context) {
        complete = page_loop().advance(context, ms, max_steps);
    });
    return complete;
}

bool ContextState::run_until_idle(std::uint32_t max_steps) {
    bool complete = false;
    with_scope([&](v8::Isolate*, v8::Local<v8::Context> context) {
        complete = page_loop().run_until_idle(context, max_steps);
    });
    return complete;
}

void ContextState::set_async_error_capture(bool enabled) {
    with_scope([&](v8::Isolate*, v8::Local<v8::Context>) { async_error_capture_ = enabled; });
}

void ContextState::record_async_error(v8::Isolate* isolate,
    v8::Local<v8::Context> context, v8::TryCatch& caught, const std::string& kind) noexcept {
    if (!caught.HasCaught()) return;
    if (access_trace_ && access_trace_->enabled() && caught.CanContinue()) {
        access_trace_->record_callback_error(kind, caught.Exception(), caught.Message());
    }
    store_async_error(isolate, context, caught, kind);
}

void ContextState::store_async_error(v8::Isolate* isolate, v8::Local<v8::Context> context,
                                     v8::TryCatch& caught, const std::string& kind) noexcept {
    if (!async_error_capture_ || !caught.HasCaught()) return;
    try {
        if (async_errors_.size() >= 1000) { ++dropped_async_errors_; return; }
        auto error = extract_js_error(isolate, context, caught, "");
        async_errors_.push_back({std::move(error), kind, {}});
    } catch (...) {}
}

void ContextState::observe_async_message(v8::Local<v8::Message> message,
                                         v8::Local<v8::Value> exception) noexcept {
    if (exception.IsEmpty()) return;
    if (access_trace_ && access_trace_->enabled()) {
        access_trace_->record_callback_error("microtask", exception, message);
    }
    if (!async_error_capture_) return;
    auto isolate = isolate_host_->isolate();
    v8::TryCatch caught(isolate);
    isolate->ThrowException(exception);
    store_async_error(isolate, isolate->GetCurrentContext(), caught, "microtask");
    caught.Reset();
}

void ContextState::observe_promise_rejection(v8::PromiseRejectMessage message) noexcept {
    if (access_trace_ && access_trace_->enabled() &&
        message.GetEvent() == v8::kPromiseRejectWithNoHandler) {
        access_trace_->observe_rejection(message.GetPromise());
    }
    if (!async_error_capture_) return;
    try {
        auto isolate = isolate_host_->isolate();
        if (message.GetEvent() == v8::kPromiseHandlerAddedAfterReject) {
            async_errors_.erase(std::remove_if(async_errors_.begin(), async_errors_.end(),
                [&](const AsyncErrorRecord& entry) {
                    return !entry.promise.IsEmpty() && entry.promise.Get(isolate) == message.GetPromise();
                }), async_errors_.end());
        } else if (message.GetEvent() == v8::kPromiseRejectWithNoHandler) {
            v8::TryCatch caught(isolate);
            isolate->ThrowException(message.GetValue());
            const auto before = async_errors_.size();
            store_async_error(isolate, isolate->GetCurrentContext(), caught, "promise");
            if (async_errors_.size() > before) async_errors_.back().promise.Reset(isolate, message.GetPromise());
            caught.Reset();
        }
    } catch (...) {}
}

py::dict ContextState::read_async_errors(bool clear) {
    py::dict result;
    with_scope([&](v8::Isolate*, v8::Local<v8::Context>) {
        py::list errors;
        for (const auto& entry : async_errors_) {
            py::dict error;
            error["kind"] = entry.kind;
            error["name"] = entry.error.name;
            error["message"] = entry.error.message;
            error["stack"] = entry.error.stack;
            error["resource_name"] = entry.error.resource_name;
            error["line"] = entry.error.has_line ? py::cast(entry.error.line) : py::none();
            error["column"] = entry.error.has_column ? py::cast(entry.error.column) : py::none();
            errors.append(error);
        }
        result["errors"] = errors;
        result["dropped_errors"] = dropped_async_errors_;
        result["max_errors"] = 1000;
        if (clear) { async_errors_.clear(); dropped_async_errors_ = 0; }
    });
    return result;
}

std::uint64_t ContextState::retain_value(v8::Local<v8::Value> value) {
    std::lock_guard<std::mutex> table_lock(table_mutex_);
    const std::uint64_t id = next_id_++;
    values_[id].Reset(isolate_host_->isolate(), value);
    return id;
}

v8::Local<v8::Value> ContextState::local_value(std::uint64_t id) {
    std::lock_guard<std::mutex> table_lock(table_mutex_);
    auto it = values_.find(id);
    if (it == values_.end()) {
        // The handle is gone (context torn down, or the wrapper is otherwise no
        // longer backed). Fail safely rather than dereference an empty handle.
        throw ContextDisposedError();
    }
    return it->second.Get(isolate_host_->isolate());
}

void ContextState::release_value(std::uint64_t id) noexcept {
    std::lock_guard<std::mutex> table_lock(table_mutex_);
    auto it = values_.find(id);
    if (it != values_.end()) {
        it->second.Reset();
        values_.erase(it);
    }
}

std::string ContextState::value_type_name(std::uint64_t id) {
    OperationScope guard(*this);
    v8::Isolate* isolate = isolate_host_->isolate();
    v8::Locker locker(isolate);
    v8::Isolate::Scope isolate_scope(isolate);
    v8::HandleScope handle_scope(isolate);
    v8::Local<v8::Value> value = local_value(id);
    return describe_js_type(value);
}

py::object ContextState::value_to_py(std::uint64_t id) {
    OperationScope guard(*this);
    v8::Isolate* isolate = isolate_host_->isolate();
    v8::Locker locker(isolate);
    v8::Isolate::Scope isolate_scope(isolate);
    v8::HandleScope handle_scope(isolate);
    v8::Local<v8::Context> context = context_.Get(isolate);
    v8::Context::Scope context_scope(context);
    v8::Local<v8::Value> value = local_value(id);
    return to_python_deep(isolate, context, value);
}

py::object ContextState::eval(const std::string& source, bool to_py,
                              const std::string& name,
                              const std::string& source_kind) {
    OperationScope guard(*this);

    // M9-2: stamp this script's resource name onto the watch registry for the
    // duration of the run, so a watched host-method call made by this script is
    // attributed to it. Save/restore handles any (future) nesting; no-op if the
    // page has no watch registry.
    struct WatchResourceGuard {
        WatchRegistry* registry;
        std::string previous;
        ~WatchResourceGuard() {
            if (registry != nullptr) {
                registry->set_current_resource(previous);
            }
        }
    } watch_guard{watch_, watch_ != nullptr ? watch_->current_resource()
                                            : std::string()};
    if (watch_ != nullptr) {
        watch_->set_current_resource(name);
    }

    v8::Isolate* isolate = isolate_host_->isolate();
    v8::Locker locker(isolate);
    v8::Isolate::Scope isolate_scope(isolate);
    v8::HandleScope handle_scope(isolate);
    v8::Local<v8::Context> context = context_.Get(isolate);
    v8::Context::Scope context_scope(context);
    v8::TryCatch try_catch(isolate);

    v8::Local<v8::Value> result;
    bool ok = false;
    JsErrorData error_data;
    {
        // Compile + execute (and structured error extraction) without the GIL.
        py::gil_scoped_release release_gil;

        v8::Local<v8::String> source_string;
        v8::Local<v8::String> resource_name;
        if (!v8::String::NewFromUtf8(isolate, source.data(),
                                     v8::NewStringType::kNormal,
                                     static_cast<int>(source.size()))
                 .ToLocal(&source_string)) {
            error_data.message = "failed to allocate source string";
            error_data.resource_name = name;
        } else if (!v8::String::NewFromUtf8(isolate, name.data(),
                                            v8::NewStringType::kNormal,
                                            static_cast<int>(name.size()))
                        .ToLocal(&resource_name)) {
            error_data.message = "failed to allocate script name";
            error_data.resource_name = name;
        } else {
            v8::ScriptOrigin origin(resource_name);
            v8::Local<v8::Script> script;
            if (!v8::Script::Compile(context, source_string, &origin)
                     .ToLocal(&script)) {
                error_data = extract_js_error(isolate, context, try_catch, name);
            } else {
                // Attribute host accesses to this script only for the duration
                // of Run. Error extraction and to_py conversion happen outside
                // this scope and therefore surface as source_kind "unknown".
                bool run_ok = false;
                {
                    AccessTrace::SourceScope trace_scope(access_trace_, name,
                                                         source_kind);
                    run_ok = script->Run(context).ToLocal(&result);
                }
                if (!run_ok) {
                    error_data =
                        extract_js_error(isolate, context, try_catch, name);
                } else {
                    ok = true;
                }
            }
        }
    }  // GIL reacquired

    if (!ok) {
        throw JsEvalError(std::move(error_data));
    }

    if (to_py) {
        // Recursive conversion; unsupported types/cycles/depth -> JSConversionError.
        return to_python_deep(isolate, context, result);
    }
    // to_py=False: primitives convert directly; complex values become a
    // context-bound JSValue wrapper (retained in the handle table).
    py::object primitive;
    if (try_convert_primitive(isolate, context, result, primitive)) {
        return primitive;
    }
    const std::uint64_t id = retain_value(result);
    return py::cast(JsValue(shared_from_this(), id));
}

}  // namespace iv8
