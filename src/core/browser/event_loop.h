#pragma once

#include <cstdint>
#include <unordered_map>
#include <vector>

#include "iv8/v8_headers.h"

namespace iv8 {
class ContextState;
}

namespace iv8::browser {

// One Page generation's explicit task queues. The owning ContextState enters
// the operation guard and V8 scopes before every pump. Registration and
// cancellation from JS reuse that guard, including during nested callbacks.
class EventLoop final {
public:
    EventLoop(ContextState& state, v8::Isolate* isolate)
        : state_(state), isolate_(isolate) {}

    EventLoop(const EventLoop&) = delete;
    EventLoop& operator=(const EventLoop&) = delete;

    std::int64_t register_timer(v8::Local<v8::Function> callback,
                                std::int32_t delay, bool repeating,
                                bool user_cancelable, int priority_rank);
    void clear_timer(std::int64_t id);
    void clear_internal_timer(std::int64_t id);
    void update_internal_timer_priority(std::int64_t id, int priority_rank);
    std::int64_t register_animation_frame(v8::Local<v8::Function> callback);
    void cancel_animation_frame(std::int64_t handle);
    std::int64_t register_idle_callback(v8::Local<v8::Function> callback,
                                       std::int32_t timeout);
    void cancel_idle_callback(std::int64_t handle);
    std::int64_t time_ms() const { return virtual_now_ms_; }

    // Legacy queue pumps each process one snapshot without advancing time.
    void run_timers(v8::Local<v8::Context> context);
    void run_animation_frame(v8::Local<v8::Context> context);
    void run_idle_callbacks(v8::Local<v8::Context> context);

    // The virtual-clock facade checkpoints microtasks before and after work.
    bool tick(v8::Local<v8::Context> context);
    bool advance(v8::Local<v8::Context> context, std::int64_t ms,
                 std::uint32_t max_steps);
    bool run_until_idle(v8::Local<v8::Context> context, std::uint32_t max_steps);

private:
    ContextState& state_;
    v8::Isolate* const isolate_;

    // Run at most one current timer, due frame or idle round, in that order
    // for equal due times. Return false when no current work can run.
    bool run_current_task(v8::Local<v8::Context> context);

    // Timer registry (M2-4). Only mutated under the operation guard (during eval
    // for register/clear, and inside run_timers), and reset in teardown() before
    // isolate disposal — so no separate mutex is needed.
    struct TimerEntry {
        v8::Global<v8::Function> callback;
        std::int32_t delay = 0;
        bool repeating = false;
        // BOM-02 uses the existing task queue for related-app result delivery.
        // Its internal entry is not a user timer and cannot be cleared by JS.
        bool user_cancelable = true;
        int priority_rank = 3;
        std::uint64_t seq = 0;
        // M11-29: virtual due time; unused by the legacy run_timers() path.
        std::int64_t due_ms = 0;
    };
    std::unordered_map<std::int64_t, TimerEntry> timers_;
    std::int64_t next_timer_id_ = 1;
    std::uint64_t next_timer_seq_ = 0;
    // M11-29 virtual clock, reset with the generation.
    std::int64_t virtual_now_ms_ = 0;

    // M11-30 virtual frame clock. The interval is deliberately fixed: this
    // runtime has no display refresh or vsync.
    static constexpr std::int64_t kFrameIntervalMs = 16;
    std::int64_t next_frame_due_ms_ = kFrameIntervalMs;

    // M11-29/M11-30 helpers. `bounded` selects timers with due_ms <= limit; the
    // unbounded form returns the globally earliest timer. Returns -1 when none.
    std::int64_t next_timer_due(std::int64_t limit, bool bounded) const;
    // Select the highest-priority currently runnable timer (due_ms <= virtual_now_ms_),
    // ordered by (priority_rank, due_ms, seq). Returns -1 when none are due.
    std::int64_t next_runnable_timer() const;
    // Effective next frame boundary, or -1 when no frame callbacks are queued.
    std::int64_t next_frame_due() const;
    // Fire one timer under the already-held operation guard/scopes; repeating
    // timers are rescheduled before the callback, one-shots are removed first.
    void fire_timer_locked(v8::Local<v8::Context> context, std::int64_t id);
    // Frame and idle pumps snapshot handles so in-flight cancellations are
    // honored without running callbacks registered during the current turn.
    void fire_animation_frame_locked(v8::Local<v8::Context> context, bool drain_between);
    void fire_idle_round_locked(v8::Local<v8::Context> context, bool drain_between);

    // Animation-frame queue (M11-2). A vector, not a map: RAF is strict FIFO with
    // no delay key, so registration order IS the run order and a vector preserves
    // it without a sort. Same concurrency story as timers_: only mutated under the
    // operation guard (during eval for request/cancel, and inside
    // run_animation_frame), and reset in teardown() before isolate disposal — so it
    // needs no separate mutex. The handle space is independent of the timer ids.
    struct AnimationFrameEntry {
        std::int64_t handle = 0;
        v8::Global<v8::Function> callback;
    };
    std::vector<AnimationFrameEntry> animation_frames_;
    std::int64_t next_animation_frame_handle_ = 1;

    // Idle-callback queue (M11-3). Same shape and concurrency story as
    // animation_frames_ above (vector = FIFO, guard-only mutation, reset in
    // teardown before isolate disposal), with its own independent handle space.
    // `timeout` holds the validated options.timeout in ms (-1 = absent) and is
    // recorded ONLY — this phase implements no real timeout firing semantics.
    struct IdleCallbackEntry {
        std::int64_t handle = 0;
        std::int32_t timeout = -1;
        v8::Global<v8::Function> callback;
    };
    std::vector<IdleCallbackEntry> idle_callbacks_;
    std::int64_t next_idle_callback_handle_ = 1;
};

}  // namespace iv8::browser
