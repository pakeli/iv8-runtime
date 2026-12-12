#include "iv8/context_host.h"

#include <algorithm>
#include <cstdint>
#include <limits>
#include <string>
#include <utility>
#include <vector>

#include "iv8/access_trace.h"
#include "iv8/access_origin.h"
#include "iv8/engine_runtime.h"
#include "iv8/js_exception.h"
#include "iv8/js_value.h"
#include "iv8/value_converter.h"
#include "iv8/watch_registry.h"
#include "browser/window/window_trace_support.h"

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

std::int64_t saturating_add_ms(std::int64_t a, std::int64_t b) {
    constexpr std::int64_t kMax = std::numeric_limits<std::int64_t>::max();
    if (b > 0 && a > kMax - b) {
        return kMax;
    }
    return a + b;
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
    // 1b. reset any scheduled timer callbacks (isolate still alive)
    for (auto& entry : timers_) {
        entry.second.callback.Reset();
    }
    timers_.clear();
    // 1b'. M11-2: same for any pending animation-frame callbacks (isolate still
    // alive — a Global cannot be reset after isolate disposal).
    for (auto& entry : animation_frames_) {
        entry.callback.Reset();
    }
    animation_frames_.clear();
    // 1b''. M11-3: same for any pending idle callbacks (isolate still alive).
    for (auto& entry : idle_callbacks_) {
        entry.callback.Reset();
    }
    idle_callbacks_.clear();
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

std::int64_t ContextState::register_timer(v8::Local<v8::Function> callback,
                                          std::int32_t delay, bool repeating,
                                          bool user_cancelable,
                                          int priority_rank) {
    const std::int64_t id = next_timer_id_++;
    TimerEntry entry;
    entry.callback.Reset(isolate_host_->isolate(), callback);
    entry.delay = delay < 0 ? 0 : delay;
    entry.repeating = repeating;
    entry.user_cancelable = user_cancelable;
    entry.priority_rank = priority_rank;
    entry.seq = next_timer_seq_++;
    // M11-29: due time for the deterministic event-loop facade. The legacy
    // run_timers() path keeps ignoring this field.
    entry.due_ms = saturating_add_ms(
        virtual_now_ms_, static_cast<std::int64_t>(entry.delay));
    timers_.emplace(id, std::move(entry));
    return id;
}

void ContextState::clear_timer(std::int64_t id) {
    auto it = timers_.find(id);
    if (it != timers_.end() && it->second.user_cancelable) {
        it->second.callback.Reset();
        timers_.erase(it);
    }
}

void ContextState::clear_internal_timer(std::int64_t id) {
    auto it = timers_.find(id);
    if (it != timers_.end()) {
        it->second.callback.Reset();
        timers_.erase(it);
    }
}

void ContextState::update_internal_timer_priority(std::int64_t id,
                                                  int priority_rank) {
    auto it = timers_.find(id);
    if (it != timers_.end()) {
        it->second.priority_rank = priority_rank;
    }
}

void ContextState::run_timers() {
    OperationScope guard(*this);
    v8::Isolate* isolate = isolate_host_->isolate();
    v8::Locker locker(isolate);
    v8::Isolate::Scope isolate_scope(isolate);
    v8::HandleScope handle_scope(isolate);
    v8::Local<v8::Context> context = context_.Get(isolate);
    v8::Context::Scope context_scope(context);

    // Snapshot the currently-scheduled timers, ordered by (delay, priority_rank, seq).
    // Timers scheduled by a callback during this pump are NOT in the snapshot, so they
    // fire on the next pump (bounded, loop-safe).
    std::vector<std::int64_t> order;
    order.reserve(timers_.size());
    for (const auto& kv : timers_) {
        order.push_back(kv.first);
    }
    std::sort(order.begin(), order.end(),
              [this](std::int64_t a, std::int64_t b) {
                  const TimerEntry& ta = timers_.at(a);
                  const TimerEntry& tb = timers_.at(b);
                  if (ta.delay != tb.delay) {
                      return ta.delay < tb.delay;
                  }
                  if (ta.priority_rank != tb.priority_rank) {
                      return ta.priority_rank < tb.priority_rank;
                  }
                  return ta.seq < tb.seq;
              });

    for (std::int64_t id : order) {
        auto it = timers_.find(id);
        if (it == timers_.end()) {
            continue;  // cancelled by an earlier callback in this pump
        }
        v8::Local<v8::Function> callback = it->second.callback.Get(isolate);
        if (!it->second.repeating) {
            it->second.callback.Reset();
            timers_.erase(it);  // one-shot: gone before it runs
        }
        v8::TryCatch try_catch(isolate);
        {
            py::gil_scoped_release release_gil;
            v8::Local<v8::Value> recv = context->Global();
            auto user_origin = access_user_scope(isolate);
            (void)callback->Call(context, recv, 0, nullptr);
        }
        if (try_catch.HasCaught()) {
            record_async_error(isolate, context, try_catch, "timer");
            try_catch.Reset();  // swallow: page/context stays usable
        }
    }
}

std::int64_t ContextState::next_timer_due(std::int64_t limit,
                                          bool bounded) const {
    std::int64_t best_id = -1;
    std::int64_t best_due = 0;
    int best_prio = 0;
    std::uint64_t best_seq = 0;
    for (const auto& entry : timers_) {
        if (bounded && entry.second.due_ms > limit) {
            continue;
        }
        if (best_id < 0 || entry.second.due_ms < best_due ||
            (entry.second.due_ms == best_due &&
             (entry.second.priority_rank < best_prio ||
              (entry.second.priority_rank == best_prio &&
               entry.second.seq < best_seq)))) {
            best_id = entry.first;
            best_due = entry.second.due_ms;
            best_prio = entry.second.priority_rank;
            best_seq = entry.second.seq;
        }
    }
    return best_id;
}

std::int64_t ContextState::next_runnable_timer() const {
    std::int64_t best_id = -1;
    int best_prio = 0;
    std::int64_t best_due = 0;
    std::uint64_t best_seq = 0;
    for (const auto& entry : timers_) {
        if (entry.second.due_ms > virtual_now_ms_) {
            continue;
        }
        if (best_id < 0 || entry.second.priority_rank < best_prio ||
            (entry.second.priority_rank == best_prio &&
             (entry.second.due_ms < best_due ||
              (entry.second.due_ms == best_due &&
               entry.second.seq < best_seq)))) {
            best_id = entry.first;
            best_prio = entry.second.priority_rank;
            best_due = entry.second.due_ms;
            best_seq = entry.second.seq;
        }
    }
    return best_id;
}

void ContextState::fire_timer_locked(v8::Isolate* isolate,
                                     v8::Local<v8::Context> context,
                                     std::int64_t id) {
    auto it = timers_.find(id);
    if (it == timers_.end()) {
        return;
    }
    v8::Local<v8::Function> callback = it->second.callback.Get(isolate);
    if (it->second.repeating) {
        // A 1ms floor keeps a zero-delay interval from making no virtual-time
        // progress; max_steps bounds genuinely endless workloads.
        const std::int64_t step =
            std::max<std::int64_t>(1, static_cast<std::int64_t>(it->second.delay));
        it->second.due_ms = saturating_add_ms(it->second.due_ms, step);
    } else {
        it->second.callback.Reset();
        timers_.erase(it);  // one-shot: gone before it runs
    }
    v8::TryCatch try_catch(isolate);
    {
        py::gil_scoped_release release_gil;
        v8::Local<v8::Value> recv = context->Global();
        auto user_origin = access_user_scope(isolate);
        (void)callback->Call(context, recv, 0, nullptr);
    }
    if (try_catch.HasCaught()) {
        record_async_error(isolate, context, try_catch, "timer");
        try_catch.Reset();  // swallow: page/context stays usable
    }
}

void ContextState::drain_microtasks_locked(v8::Isolate* isolate) {
    py::gil_scoped_release release_gil;
    auto user_origin = access_user_scope(isolate);
    isolate->PerformMicrotaskCheckpoint();
}

bool ContextState::tick() {
    OperationScope guard(*this);
    v8::Isolate* isolate = isolate_host_->isolate();
    v8::Locker locker(isolate);
    v8::Isolate::Scope isolate_scope(isolate);
    v8::HandleScope handle_scope(isolate);
    v8::Local<v8::Context> context = context_.Get(isolate);
    v8::Context::Scope context_scope(context);

    drain_microtasks_locked(isolate);
    const std::int64_t timer = next_runnable_timer();
    const std::int64_t frame = next_frame_due();
    const bool frame_due = frame >= 0 && frame <= virtual_now_ms_;
    if (timer >= 0 || frame_due) {
        const bool timer_first =
            timer >= 0 &&
            (!frame_due || timers_.at(timer).due_ms <= frame);
        if (timer_first) {
            fire_timer_locked(isolate, context, timer);
        } else {
            fire_animation_frame_locked(isolate, context, /*drain_between=*/true);
        }
        drain_microtasks_locked(isolate);
        return true;
    }
    if (!idle_callbacks_.empty()) {
        fire_idle_round_locked(isolate, context, /*drain_between=*/true);
        drain_microtasks_locked(isolate);
        return true;
    }
    return false;
}

bool ContextState::advance(std::int64_t ms, std::uint32_t max_steps) {
    OperationScope guard(*this);
    v8::Isolate* isolate = isolate_host_->isolate();
    v8::Locker locker(isolate);
    v8::Isolate::Scope isolate_scope(isolate);
    v8::HandleScope handle_scope(isolate);
    v8::Local<v8::Context> context = context_.Get(isolate);
    v8::Context::Scope context_scope(context);

    const std::int64_t delta = ms > 0 ? ms : 0;
    const std::int64_t target = saturating_add_ms(virtual_now_ms_, delta);
    drain_microtasks_locked(isolate);

    std::uint32_t steps = 0;
    while (steps < max_steps) {
        const std::int64_t timer = next_runnable_timer();
        const std::int64_t frame = next_frame_due();
        const bool frame_due = frame >= 0 && frame <= virtual_now_ms_;
        if (timer >= 0 || frame_due) {
            const bool timer_first =
                timer >= 0 &&
                (!frame_due || timers_.at(timer).due_ms <= frame);
            if (timer_first) {
                fire_timer_locked(isolate, context, timer);
            } else {
                fire_animation_frame_locked(isolate, context,
                                            /*drain_between=*/true);
            }
            drain_microtasks_locked(isolate);
            ++steps;
            continue;
        }
        if (!idle_callbacks_.empty()) {
            fire_idle_round_locked(isolate, context, /*drain_between=*/true);
            drain_microtasks_locked(isolate);
            ++steps;
            continue;
        }

        const std::int64_t next_timer_id = next_timer_due(target, true);
        const std::int64_t next_timer =
            next_timer_id >= 0 ? timers_.at(next_timer_id).due_ms : -1;
        std::int64_t next_frame = next_frame_due();
        if (next_frame > target) {
            next_frame = -1;
        }
        if (next_timer < 0 && next_frame < 0) {
            virtual_now_ms_ = target;
            drain_microtasks_locked(isolate);
            return true;
        }
        std::int64_t next = next_timer;
        if (next < 0 || (next_frame >= 0 && next_frame < next)) {
            next = next_frame;
        }
        if (next > virtual_now_ms_) {
            virtual_now_ms_ = next;
        }
    }
    // The cap may have stopped exactly after the last due task.
    if (next_timer_due(target, true) < 0 && idle_callbacks_.empty()) {
        std::int64_t frame = next_frame_due();
        if (frame < 0 || frame > target) {
            virtual_now_ms_ = target;
            drain_microtasks_locked(isolate);
            return true;
        }
    }
    return false;
}

bool ContextState::run_until_idle(std::uint32_t max_steps) {
    OperationScope guard(*this);
    v8::Isolate* isolate = isolate_host_->isolate();
    v8::Locker locker(isolate);
    v8::Isolate::Scope isolate_scope(isolate);
    v8::HandleScope handle_scope(isolate);
    v8::Local<v8::Context> context = context_.Get(isolate);
    v8::Context::Scope context_scope(context);

    drain_microtasks_locked(isolate);
    std::uint32_t steps = 0;
    while (steps < max_steps) {
        const std::int64_t timer = next_runnable_timer();
        const std::int64_t frame = next_frame_due();
        const bool frame_due = frame >= 0 && frame <= virtual_now_ms_;
        if (timer >= 0 || frame_due) {
            const bool timer_first =
                timer >= 0 &&
                (!frame_due || timers_.at(timer).due_ms <= frame);
            if (timer_first) {
                fire_timer_locked(isolate, context, timer);
            } else {
                fire_animation_frame_locked(isolate, context,
                                            /*drain_between=*/true);
            }
            drain_microtasks_locked(isolate);
            ++steps;
            continue;
        }
        if (!idle_callbacks_.empty()) {
            fire_idle_round_locked(isolate, context, /*drain_between=*/true);
            drain_microtasks_locked(isolate);
            ++steps;
            continue;
        }

        const std::int64_t next_timer_id = next_timer_due(0, false);
        const std::int64_t next_timer =
            next_timer_id >= 0 ? timers_.at(next_timer_id).due_ms : -1;
        const std::int64_t next_frame = next_frame_due();
        if (next_timer < 0 && next_frame < 0) {
            drain_microtasks_locked(isolate);
            return true;
        }
        std::int64_t next = next_timer;
        if (next < 0 || (next_frame >= 0 && next_frame < next)) {
            next = next_frame;
        }
        if (next > virtual_now_ms_) {
            virtual_now_ms_ = next;
        }
    }
    // The cap may have stopped exactly after the last task.
    if (next_timer_due(0, false) < 0 && next_frame_due() < 0 &&
        idle_callbacks_.empty()) {
        drain_microtasks_locked(isolate);
        return true;
    }
    return false;
}

std::int64_t ContextState::next_frame_due() const {
    if (animation_frames_.empty()) {
        return -1;
    }
    // If a legacy pump or a long jump left the boundary in the past, run the
    // pending frame at the current virtual time instead of fabricating a frame
    // in the past.
    return std::max(next_frame_due_ms_, virtual_now_ms_);
}

std::int64_t ContextState::register_animation_frame(
    v8::Local<v8::Function> callback) {
    const std::int64_t handle = next_animation_frame_handle_++;
    if (animation_frames_.empty()) {
        // The first callback scheduled in a quiet period targets the next
        // virtual frame boundary.
        next_frame_due_ms_ =
            saturating_add_ms(virtual_now_ms_, kFrameIntervalMs);
    }
    AnimationFrameEntry entry;
    entry.handle = handle;
    entry.callback.Reset(isolate_host_->isolate(), callback);
    animation_frames_.push_back(std::move(entry));  // FIFO: append = run last
    return handle;
}

void ContextState::cancel_animation_frame(std::int64_t handle) {
    for (auto it = animation_frames_.begin(); it != animation_frames_.end(); ++it) {
        if (it->handle == handle) {
            it->callback.Reset();
            animation_frames_.erase(it);
            return;
        }
    }
    // Unknown / already-run / already-cancelled handle: no-op (no error).
}

void ContextState::fire_animation_frame_locked(
    v8::Isolate* isolate, v8::Local<v8::Context> context, bool drain_between) {
    if (animation_frames_.empty()) {
        return;
    }
    const std::int64_t frame_due_before = next_frame_due_ms_;
    // Snapshot the HANDLES queued for this frame, in registration order. The
    // entries stay in animation_frames_ so cancel_animation_frame() (which scans
    // the live queue) keeps working mid-frame; each handle is removed from the
    // queue just before it runs.
    std::vector<std::int64_t> frame;
    frame.reserve(animation_frames_.size());
    for (const AnimationFrameEntry& entry : animation_frames_) {
        frame.push_back(entry.handle);
    }

    for (std::int64_t handle : frame) {
        // Re-look-up by handle every iteration: a callback earlier in this frame may
        // have cancelled this one (then it is gone and must not run), and appending a
        // next-frame callback may have reallocated the vector.
        const auto it = std::find_if(
            animation_frames_.begin(), animation_frames_.end(),
            [handle](const AnimationFrameEntry& e) { return e.handle == handle; });
        if (it == animation_frames_.end()) {
            continue;  // cancelled by an earlier callback in this frame
        }
        v8::Local<v8::Function> callback = it->callback.Get(isolate);
        it->callback.Reset();
        animation_frames_.erase(it);  // one-shot: dequeued before it runs
        v8::TryCatch try_catch(isolate);
        {
            py::gil_scoped_release release_gil;
            v8::Local<v8::Value> recv = context->Global();
            // M11-31: the callback receives the current virtual timestamp, the
            // same value performance.now() reports while it runs. Legacy pumps
            // do not advance the clock, so they pass the unchanged current time.
            v8::Local<v8::Value> argv[1] = {
                v8::Number::New(isolate, static_cast<double>(virtual_now_ms_))};
            auto user_origin = access_user_scope(isolate);
            (void)callback->Call(context, recv, 1, argv);
        }
        if (try_catch.HasCaught()) {
            record_async_error(isolate, context, try_catch, "animation_frame");
            try_catch.Reset();  // swallow: page/context stays usable
        }
        if (drain_between) {
            drain_microtasks_locked(isolate);
        }
    }
    // A callback may already have registered the next frame (which sets
    // next_frame_due_ms_ to now + 16); do not add another interval on top of it.
    next_frame_due_ms_ = std::max(
        saturating_add_ms(frame_due_before, kFrameIntervalMs),
        saturating_add_ms(virtual_now_ms_, kFrameIntervalMs));
}

void ContextState::run_animation_frame() {
    OperationScope guard(*this);
    v8::Isolate* isolate = isolate_host_->isolate();
    v8::Locker locker(isolate);
    v8::Isolate::Scope isolate_scope(isolate);
    v8::HandleScope handle_scope(isolate);
    v8::Local<v8::Context> context = context_.Get(isolate);
    v8::Context::Scope context_scope(context);
    fire_animation_frame_locked(isolate, context, /*drain_between=*/false);
}

namespace {

// M11-3: the fixed idle budget, in milliseconds, that IdleDeadline.timeRemaining()
// reports. A constant on purpose — this runtime has no clock, so a "real" remaining
// time would be a fabrication. 50ms matches the browser's typical idle deadline cap,
// which keeps feature-detecting scripts on a familiar code path.
constexpr double kIdleBudgetMs = 50.0;

// IdleDeadline.timeRemaining() -> Number. Deterministic: always the full budget, and
// it does not decrease while a callback runs (nothing measures elapsed time here).
void idle_deadline_time_remaining(const v8::FunctionCallbackInfo<v8::Value>& info) {
    browser::NativeApiCallTrace tracing(info, "IdleDeadline", "timeRemaining");
    info.GetReturnValue().Set(
        v8::Number::New(info.GetIsolate(), kIdleBudgetMs));
}

}  // namespace

std::int64_t ContextState::register_idle_callback(v8::Local<v8::Function> callback,
                                                  std::int32_t timeout) {
    const std::int64_t handle = next_idle_callback_handle_++;
    IdleCallbackEntry entry;
    entry.handle = handle;
    entry.timeout = timeout;  // recorded only; no real timeout semantics
    entry.callback.Reset(isolate_host_->isolate(), callback);
    idle_callbacks_.push_back(std::move(entry));  // FIFO: append = run last
    return handle;
}

void ContextState::cancel_idle_callback(std::int64_t handle) {
    for (auto it = idle_callbacks_.begin(); it != idle_callbacks_.end(); ++it) {
        if (it->handle == handle) {
            it->callback.Reset();
            idle_callbacks_.erase(it);
            return;
        }
    }
    // Unknown / already-run / already-cancelled handle: no-op (no error).
}

void ContextState::fire_idle_round_locked(
    v8::Isolate* isolate, v8::Local<v8::Context> context, bool drain_between) {
    // Snapshot THIS round's handles, in registration order. Entries stay in
    // idle_callbacks_ so cancel_idle_callback() (which scans the live queue) keeps
    // working mid-round; each handle is removed just before it runs. Only handles in
    // this snapshot run, so a callback that calls requestIdleCallback() again lands
    // in the NEXT round — the same bounded-pump guarantee as run_animation_frame().
    std::vector<std::int64_t> round;
    round.reserve(idle_callbacks_.size());
    for (const IdleCallbackEntry& entry : idle_callbacks_) {
        round.push_back(entry.handle);
    }

    for (std::int64_t handle : round) {
        const auto it = std::find_if(
            idle_callbacks_.begin(), idle_callbacks_.end(),
            [handle](const IdleCallbackEntry& e) { return e.handle == handle; });
        if (it == idle_callbacks_.end()) {
            continue;  // cancelled by an earlier callback in this round
        }
        v8::Local<v8::Function> callback = it->callback.Get(isolate);
        it->callback.Reset();
        idle_callbacks_.erase(it);  // one-shot: dequeued before it runs

        // Minimal IdleDeadline-style argument, rebuilt per callback. Deterministic
        // by design: didTimeout is always false and timeRemaining() returns a fixed
        // budget, because this runtime has no clock. Both are read-only
        // (ReadOnly|DontDelete), so a JS write is a no-op in sloppy mode / a
        // TypeError in strict mode.
        v8::Local<v8::Object> deadline = v8::Object::New(isolate);
        const void* deadline_identity = browser::native_api_identity(isolate, deadline);
        v8::Local<v8::Function> time_remaining;
        if (!v8::Function::New(context, &idle_deadline_time_remaining).ToLocal(&time_remaining) ||
            !browser::install_traced_api_data_property(isolate, context, deadline,
                "didTimeout", v8::False(isolate), deadline_identity, "host_object", "IdleDeadline",
                static_cast<v8::PropertyAttribute>(v8::ReadOnly | v8::DontDelete)) ||
            !browser::install_traced_api_data_property(isolate, context, deadline,
                "timeRemaining", time_remaining, deadline_identity, "host_object", "IdleDeadline",
                static_cast<v8::PropertyAttribute>(v8::ReadOnly | v8::DontDelete))) return;

        v8::TryCatch try_catch(isolate);
        {
            py::gil_scoped_release release_gil;
            v8::Local<v8::Value> recv = context->Global();
            v8::Local<v8::Value> argv[1] = {deadline};
            auto user_origin = access_user_scope(isolate);
            (void)callback->Call(context, recv, 1, argv);
        }
        if (try_catch.HasCaught()) {
            record_async_error(isolate, context, try_catch, "idle");
            try_catch.Reset();  // swallow: page/context stays usable
        }
        if (drain_between) {
            drain_microtasks_locked(isolate);
        }
    }
}

void ContextState::run_idle_callbacks() {
    OperationScope guard(*this);
    v8::Isolate* isolate = isolate_host_->isolate();
    v8::Locker locker(isolate);
    v8::Isolate::Scope isolate_scope(isolate);
    v8::HandleScope handle_scope(isolate);
    v8::Local<v8::Context> context = context_.Get(isolate);
    v8::Context::Scope context_scope(context);
    fire_idle_round_locked(isolate, context, /*drain_between=*/false);
}

void ContextState::run_jobs() {
    OperationScope guard(*this);
    v8::Isolate* isolate = isolate_host_->isolate();
    v8::Locker locker(isolate);
    v8::Isolate::Scope isolate_scope(isolate);
    v8::HandleScope handle_scope(isolate);
    v8::Local<v8::Context> context = context_.Get(isolate);
    v8::Context::Scope context_scope(context);
    py::gil_scoped_release release_gil;
    auto user_origin = access_user_scope(isolate);
    isolate->PerformMicrotaskCheckpoint();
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
