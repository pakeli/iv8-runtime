#include <algorithm>
#include <limits>
#include <utility>

#include <pybind11/pybind11.h>

#include "event_loop.h"
#include "iv8/access_origin.h"
#include "iv8/context_host.h"
#include "window/window_trace_support.h"

namespace py = pybind11;

namespace iv8::browser {

namespace {

std::int64_t saturating_add_ms(std::int64_t start, std::int64_t delay) {
    constexpr std::int64_t kMax = std::numeric_limits<std::int64_t>::max();
    if (delay > 0 && start > kMax - delay) {
        return kMax;
    }
    return start + delay;
}

// Idle callbacks receive a fixed budget in the offline Page profile.
constexpr double kIdleBudgetMs = 50.0;

void idle_deadline_time_remaining(const v8::FunctionCallbackInfo<v8::Value>& info) {
    NativeApiCallTrace tracing(info, "IdleDeadline", "timeRemaining");
    info.GetReturnValue().Set(
        v8::Number::New(info.GetIsolate(), kIdleBudgetMs));
}

}  // namespace

std::int64_t EventLoop::register_timer(v8::Local<v8::Function> callback,
                                       std::int32_t delay, bool repeating,
                                       bool user_cancelable, int priority_rank) {
    const std::int64_t id = next_timer_id_++;
    TimerEntry entry;
    entry.callback.Reset(isolate_, callback);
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

void EventLoop::clear_timer(std::int64_t id) {
    auto it = timers_.find(id);
    if (it != timers_.end() && it->second.user_cancelable) {
        it->second.callback.Reset();
        timers_.erase(it);
    }
}

void EventLoop::clear_internal_timer(std::int64_t id) {
    auto it = timers_.find(id);
    if (it != timers_.end()) {
        it->second.callback.Reset();
        timers_.erase(it);
    }
}

void EventLoop::update_internal_timer_priority(std::int64_t id,
                                               int priority_rank) {
    auto it = timers_.find(id);
    if (it != timers_.end()) {
        it->second.priority_rank = priority_rank;
    }
}

void EventLoop::run_timers(v8::Local<v8::Context> context) {
    // Snapshot the currently-scheduled timers, ordered by (delay, priority_rank, seq).
    // Timers scheduled by a callback during this pump are NOT in the snapshot, so they
    // fire on the next pump (bounded, loop-safe).
    std::vector<std::int64_t> order;
    order.reserve(timers_.size());
    for (const auto& entry : timers_) {
        order.push_back(entry.first);
    }
    std::sort(order.begin(), order.end(),
              [this](std::int64_t left_id, std::int64_t right_id) {
                  const TimerEntry& left = timers_.at(left_id);
                  const TimerEntry& right = timers_.at(right_id);
                  if (left.delay != right.delay) {
                      return left.delay < right.delay;
                  }
                  if (left.priority_rank != right.priority_rank) {
                      return left.priority_rank < right.priority_rank;
                  }
                  return left.seq < right.seq;
              });

    for (std::int64_t id : order) {
        auto it = timers_.find(id);
        if (it == timers_.end()) {
            continue;  // cancelled by an earlier callback in this pump
        }
        v8::Local<v8::Function> callback = it->second.callback.Get(isolate_);
        if (!it->second.repeating) {
            it->second.callback.Reset();
            timers_.erase(it);  // one-shot: gone before it runs
        }
        v8::TryCatch try_catch(isolate_);
        {
            py::gil_scoped_release release_gil;
            v8::Local<v8::Value> recv = context->Global();
            auto user_origin = access_user_scope(isolate_);
            (void)callback->Call(context, recv, 0, nullptr);
        }
        if (try_catch.HasCaught()) {
            state_.record_async_error(isolate_, context, try_catch, "timer");
            try_catch.Reset();  // swallow: page/context stays usable
        }
    }
}

std::int64_t EventLoop::next_timer_due(std::int64_t limit,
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

std::int64_t EventLoop::next_runnable_timer() const {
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

void EventLoop::fire_timer_locked(v8::Local<v8::Context> context, std::int64_t id) {
    auto it = timers_.find(id);
    if (it == timers_.end()) {
        return;
    }
    v8::Local<v8::Function> callback = it->second.callback.Get(isolate_);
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
    v8::TryCatch try_catch(isolate_);
    {
        py::gil_scoped_release release_gil;
        v8::Local<v8::Value> recv = context->Global();
        auto user_origin = access_user_scope(isolate_);
        (void)callback->Call(context, recv, 0, nullptr);
    }
    if (try_catch.HasCaught()) {
        state_.record_async_error(isolate_, context, try_catch, "timer");
        try_catch.Reset();  // swallow: page/context stays usable
    }
}

bool EventLoop::tick(v8::Local<v8::Context> context) {
    state_.drain_microtasks_locked();
    return run_current_task(context);
}

bool EventLoop::run_current_task(v8::Local<v8::Context> context) {
    const std::int64_t timer = next_runnable_timer();
    const std::int64_t frame = next_frame_due();
    const bool frame_due = frame >= 0 && frame <= virtual_now_ms_;
    if (timer >= 0 || frame_due) {
        const bool timer_first =
            timer >= 0 &&
            (!frame_due || timers_.at(timer).due_ms <= frame);
        if (timer_first) {
            fire_timer_locked(context, timer);
        } else {
            fire_animation_frame_locked(context, /*drain_between=*/true);
        }
        state_.drain_microtasks_locked();
        return true;
    }
    if (!idle_callbacks_.empty()) {
        fire_idle_round_locked(context, /*drain_between=*/true);
        state_.drain_microtasks_locked();
        return true;
    }
    return false;
}

bool EventLoop::advance(v8::Local<v8::Context> context, std::int64_t ms,
                        std::uint32_t max_steps) {
    const std::int64_t delta = ms > 0 ? ms : 0;
    const std::int64_t target = saturating_add_ms(virtual_now_ms_, delta);
    state_.drain_microtasks_locked();

    std::uint32_t steps = 0;
    while (steps < max_steps) {
        if (run_current_task(context)) {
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
            state_.drain_microtasks_locked();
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
            state_.drain_microtasks_locked();
            return true;
        }
    }
    return false;
}

bool EventLoop::run_until_idle(v8::Local<v8::Context> context, std::uint32_t max_steps) {
    state_.drain_microtasks_locked();
    std::uint32_t steps = 0;
    while (steps < max_steps) {
        if (run_current_task(context)) {
            ++steps;
            continue;
        }

        const std::int64_t next_timer_id = next_timer_due(0, false);
        const std::int64_t next_timer =
            next_timer_id >= 0 ? timers_.at(next_timer_id).due_ms : -1;
        const std::int64_t next_frame = next_frame_due();
        if (next_timer < 0 && next_frame < 0) {
            state_.drain_microtasks_locked();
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
        state_.drain_microtasks_locked();
        return true;
    }
    return false;
}

std::int64_t EventLoop::next_frame_due() const {
    if (animation_frames_.empty()) {
        return -1;
    }
    // If a legacy pump or a long jump left the boundary in the past, run the
    // pending frame at the current virtual time instead of fabricating a frame
    // in the past.
    return std::max(next_frame_due_ms_, virtual_now_ms_);
}

std::int64_t EventLoop::register_animation_frame(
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
    entry.callback.Reset(isolate_, callback);
    animation_frames_.push_back(std::move(entry));  // FIFO: append = run last
    return handle;
}

void EventLoop::cancel_animation_frame(std::int64_t handle) {
    for (auto it = animation_frames_.begin(); it != animation_frames_.end(); ++it) {
        if (it->handle == handle) {
            it->callback.Reset();
            animation_frames_.erase(it);
            return;
        }
    }
    // Unknown / already-run / already-cancelled handle: no-op (no error).
}

void EventLoop::fire_animation_frame_locked(
    v8::Local<v8::Context> context, bool drain_between) {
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
            [handle](const AnimationFrameEntry& entry) { return entry.handle == handle; });
        if (it == animation_frames_.end()) {
            continue;  // cancelled by an earlier callback in this frame
        }
        v8::Local<v8::Function> callback = it->callback.Get(isolate_);
        it->callback.Reset();
        animation_frames_.erase(it);  // one-shot: dequeued before it runs
        v8::TryCatch try_catch(isolate_);
        {
            py::gil_scoped_release release_gil;
            v8::Local<v8::Value> recv = context->Global();
            // M11-31: the callback receives the current virtual timestamp, the
            // same value performance.now() reports while it runs. Legacy pumps
            // do not advance the clock, so they pass the unchanged current time.
            v8::Local<v8::Value> argv[1] = {
                v8::Number::New(isolate_, static_cast<double>(virtual_now_ms_))};
            auto user_origin = access_user_scope(isolate_);
            (void)callback->Call(context, recv, 1, argv);
        }
        if (try_catch.HasCaught()) {
            state_.record_async_error(isolate_, context, try_catch, "animation_frame");
            try_catch.Reset();  // swallow: page/context stays usable
        }
        if (drain_between) {
            state_.drain_microtasks_locked();
        }
    }
    // A callback may already have registered the next frame (which sets
    // next_frame_due_ms_ to now + 16); do not add another interval on top of it.
    next_frame_due_ms_ = std::max(
        saturating_add_ms(frame_due_before, kFrameIntervalMs),
        saturating_add_ms(virtual_now_ms_, kFrameIntervalMs));
}

void EventLoop::run_animation_frame(v8::Local<v8::Context> context) {
    fire_animation_frame_locked(context, /*drain_between=*/false);
}

std::int64_t EventLoop::register_idle_callback(v8::Local<v8::Function> callback,
                                               std::int32_t timeout) {
    const std::int64_t handle = next_idle_callback_handle_++;
    IdleCallbackEntry entry;
    entry.handle = handle;
    entry.timeout = timeout;  // recorded only; no real timeout semantics
    entry.callback.Reset(isolate_, callback);
    idle_callbacks_.push_back(std::move(entry));  // FIFO: append = run last
    return handle;
}

void EventLoop::cancel_idle_callback(std::int64_t handle) {
    for (auto it = idle_callbacks_.begin(); it != idle_callbacks_.end(); ++it) {
        if (it->handle == handle) {
            it->callback.Reset();
            idle_callbacks_.erase(it);
            return;
        }
    }
    // Unknown / already-run / already-cancelled handle: no-op (no error).
}

void EventLoop::fire_idle_round_locked(
    v8::Local<v8::Context> context, bool drain_between) {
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
            [handle](const IdleCallbackEntry& entry) { return entry.handle == handle; });
        if (it == idle_callbacks_.end()) {
            continue;  // cancelled by an earlier callback in this round
        }
        v8::Local<v8::Function> callback = it->callback.Get(isolate_);
        it->callback.Reset();
        idle_callbacks_.erase(it);  // one-shot: dequeued before it runs

        // Minimal IdleDeadline-style argument, rebuilt per callback. Deterministic
        // by design: didTimeout is always false and timeRemaining() returns a fixed
        // budget regardless of elapsed time. Both are read-only
        // (ReadOnly|DontDelete), so a JS write is a no-op in sloppy mode / a
        // TypeError in strict mode.
        v8::Local<v8::Object> deadline = v8::Object::New(isolate_);
        const void* deadline_identity = native_api_identity(isolate_, deadline);
        v8::Local<v8::Function> time_remaining;
        if (!v8::Function::New(context, &idle_deadline_time_remaining).ToLocal(&time_remaining) ||
            !install_traced_api_data_property(isolate_, context, deadline,
                "didTimeout", v8::False(isolate_), deadline_identity, "host_object", "IdleDeadline",
                static_cast<v8::PropertyAttribute>(v8::ReadOnly | v8::DontDelete)) ||
            !install_traced_api_data_property(isolate_, context, deadline,
                "timeRemaining", time_remaining, deadline_identity, "host_object", "IdleDeadline",
                static_cast<v8::PropertyAttribute>(v8::ReadOnly | v8::DontDelete))) return;

        v8::TryCatch try_catch(isolate_);
        {
            py::gil_scoped_release release_gil;
            v8::Local<v8::Value> recv = context->Global();
            v8::Local<v8::Value> argv[1] = {deadline};
            auto user_origin = access_user_scope(isolate_);
            (void)callback->Call(context, recv, 1, argv);
        }
        if (try_catch.HasCaught()) {
            state_.record_async_error(isolate_, context, try_catch, "idle");
            try_catch.Reset();  // swallow: page/context stays usable
        }
        if (drain_between) {
            state_.drain_microtasks_locked();
        }
    }
}

void EventLoop::run_idle_callbacks(v8::Local<v8::Context> context) {
    fire_idle_round_locked(context, /*drain_between=*/false);
}

}  // namespace iv8::browser
