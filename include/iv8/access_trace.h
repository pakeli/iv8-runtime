#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "iv8/v8_headers.h"

namespace iv8 {

enum class AccessOperation {
    kGet,
    kSet,
    kSetAttempt,
    kCall,
    kGetProbe,
    kGetMethod,
    kHas,
    kDelete,
    kOwnKeys,
    kGetOwnPropertyDescriptor,
    kDefineProperty,
};

enum class AccessOriginKind { kRuntime, kUser, kRuntimeBridge };

// Snapshots retain native values only. Pending Promise observations can share
// a site with their issuing event after the synchronous batch has been drained.
struct AccessFrame {
    int script_id = 0;
    int line = 0;
    int column = 0;
    std::string script_name;
    std::string function_name;
};

using FrameRef = std::shared_ptr<const AccessFrame>;

struct AccessSource {
    FrameRef location;
    std::vector<FrameRef> frames;
};

struct AccessEvent {
    AccessSource source;
    std::uint64_t seq = 0;
    std::uint64_t generation = 0;
    std::uint64_t object_id = 0;
    std::string object_type;
    std::string label;
    std::string member;
    std::string member_kind;  // optional "symbol" for symbol keys
    std::string operation;   // get | set | set_attempt | call | get_probe | get_method |
                             // has | delete | own_keys |
                             // get_own_property_descriptor | define_property
    std::string phase;       // "enter"
    std::string resolution;  // reason for a probe, rejection or attempted write
    std::string resource_name;
    std::string source_kind;
    // Step 6a completion fields for generic HostObject get/set/call. They are
    // attached to the same event after dispatch; get_probe and independent
    // native callbacks leave them empty.
    std::string promise_state;  // state at the host return, when applicable
    std::string outcome;        // "returned" | "threw" | "attempted" | "rejected"
    std::string value_type;     // optional trusted native interface name
    std::string value_summary;  // get/set
    std::uint64_t argument_count = 0;
    std::vector<std::string> argument_types;  // positional; empty entries mean unknown
    std::vector<std::string> argument_summaries;  // all arguments
    std::string return_type;    // optional trusted native interface name
    std::string return_summary;                   // call
    std::string receiver_type;  // optional trusted native interface name
    std::string receiver_summary;  // optional raw this, separate from arguments
    std::string receiver_label;    // optional direct native HostObject label
    // Step 6h: best-effort synchronous exception metadata. These fields are
    // populated only when a traced native entry actually throws; asynchronous
    // failures may leave them absent.
    std::string exception_name;
    std::string exception_message;
    std::string exception_stack;
    std::string exception_location;
};

// Completion data attached to an already-recorded event. Kept separate so the
// enter path stays allocation-light and the record lock is not held during the
// host implementation.
struct AccessCompletion {
    std::string outcome;
    std::string value_summary;
    std::string value_type;
    std::uint64_t argument_count = 0;
    std::vector<std::string> argument_types;  // positional; empty entries mean unknown
    std::vector<std::string> argument_summaries;
    std::string return_type;    // optional trusted native interface name
    std::string return_summary;
    std::string receiver_type;  // optional trusted native interface name
    std::string receiver_summary;
    std::string receiver_label;
    std::string exception_name;
    std::string exception_message;
    std::string exception_stack;
    std::string exception_location;
};

// Async metadata has its own batch. A host Promise is correlated by the
// originating access sequence, even after the synchronous batch was drained.
struct AsyncAccessEvent {
    AccessSource source;
    std::uint64_t generation = 0;
    std::uint64_t origin_seq = 0;
    std::uint64_t object_id = 0;
    std::string object_type;
    std::string label;
    std::string member;
    std::string member_kind;
    std::string source_kind;
    std::string resource_name;
    std::string kind;
    std::string outcome;
    std::string value_summary;
    std::string value_type;
    std::string exception_name;
    std::string exception_message;
    std::string exception_location;
    std::string exception_stack;
    bool unhandled = false;
};

struct AccessSnapshot {
    std::vector<AsyncAccessEvent> async_events;
    std::size_t pending_promises = 0;
    std::uint64_t dropped_async_events = 0;
    std::vector<AccessEvent> events;
    bool enabled = false;
    std::uint64_t generation = 0;
    std::size_t max_events = 0;
    std::uint64_t dropped_events = 0;
};

// Page-owned tracing channel for native HostObject get/set/call entry points.
// Origin checks may inspect engine stack metadata before the write lock. The
// locked store only handles native strings/integers; no V8/Python operation or
// user JavaScript runs while holding its mutex.
class AccessTrace {
public:
    AccessTrace() = default;
    ~AccessTrace() = default;

    AccessTrace(const AccessTrace&) = delete;
    AccessTrace& operator=(const AccessTrace&) = delete;

    // Per-drain metadata limits, independent of V8 heap/allocator overhead.
    // A summary is either complete or causes the entire event to be omitted.
    static constexpr std::size_t kPayloadLimit = 8 * 1024 * 1024;
    // Internal tag, distinct from all typed summaries (including JS strings).
    static constexpr char kOversizeSummary[] = "oversize";
    static std::size_t summary_bytes(std::string_view text) noexcept {
        return text == kOversizeSummary ? kPayloadLimit + 1 : text.size();
    }

    // Internal mode logging lifecycle: fixed per-call capacity, no user filters.
    void enable_debug();
    void disable_debug() noexcept;

    // Advance the Page generation and clear object-ID bindings. Events keep
    // their old generation; object IDs are never reused.
    void begin_generation(std::uint64_t generation) noexcept;
    void forget_identity(const void* identity) noexcept;

    void bind_isolate(v8::Isolate* isolate) noexcept;
    void register_runtime_script(int script_id);
    bool runtime_script(int script_id) const noexcept {
        return runtime_script_ids_.contains(script_id);
    }
    bool user_entry() noexcept;

    struct OriginMark {
        int runtime_depth = -1;
        bool user_entry = false;
        bool runtime_bridge = false;
    };

    OriginMark enter_origin(v8::Isolate* isolate, AccessOriginKind kind) noexcept;
    OriginMark origin_mark() const noexcept { return origin_; }
    void restore_origin(OriginMark mark) noexcept;

    class OriginScope {
    public:
        OriginScope(AccessTrace* trace, v8::Isolate* isolate,
                    AccessOriginKind kind) noexcept;
        ~OriginScope() noexcept;
        OriginScope(const OriginScope&) = delete;
        OriginScope& operator=(const OriginScope&) = delete;
    private:
        AccessTrace* trace_ = nullptr;
        OriginMark previous_;
    };

    bool enabled() const noexcept {
        return enabled_.load(std::memory_order_acquire);
    }

    // Suppresses the internal V8 CreateDataProperty -> NamedPropertyQueryCallback
    // probe that immediately follows a pass-through setter at the exact same JS
    // instruction position (script_id, line, column).
    void mark_setter_passthrough(const void* identity, std::string_view member) noexcept;
    bool consume_setter_passthrough(const void* identity, std::string_view member) noexcept;

    // Record an event before the concrete host operation runs. Returns the
    // event's seq when it was retained, or 0 when tracing is disabled,
    // the capacity is full, or allocation failed. Never throws.
    std::uint64_t record(const void* identity, std::string_view object_type,
                         std::string_view label, std::string_view member,
                         AccessOperation operation,
                         std::string_view resolution = {},
                         std::string_view member_kind = {}) noexcept;

    // Promote the immediately preceding get_method event for this host/member
    // to a call event. Returns the promoted event's seq, or 0 when the last
    // event is not a matching method read (the caller then records a new call).
    std::uint64_t promote_last_method_read(const void* identity,
                                           std::string_view member) noexcept;

    // Attach completion data to a retained event. No-op if the seq is no longer
    // present (cleared/stopped between enter and completion). Never throws and
    // never performs V8/Python work while holding the trace mutex.
    void complete(std::uint64_t seq, AccessCompletion completion,
                  v8::Local<v8::Value> result = {}) noexcept;

    // Only called under the context guard. Never install Promise handlers or
    // run JavaScript for diagnostics. V8 handles must be reset before disposal.
    void record_callback_error(std::string_view kind, v8::Local<v8::Value> error,
                               v8::Local<v8::Message> message) noexcept;
    void observe_rejection(v8::Local<v8::Promise> promise) noexcept;
    void reset_async() noexcept;
    void capture_async_source(AsyncAccessEvent& event, v8::Local<v8::StackTrace> stack,
                              v8::Local<v8::Message> message) noexcept;

    // Consume the completed batch; sequence/generation/object IDs are preserved.
    AccessSnapshot drain();

    // RAII source attribution. Nested scopes restore the previous resource and
    // source kind. Resource/source strings are copied before returning.
    class SourceScope {
    public:
        SourceScope(AccessTrace* trace, std::string resource,
                    std::string source_kind) noexcept;
        ~SourceScope() noexcept;

        SourceScope(const SourceScope&) = delete;
        SourceScope& operator=(const SourceScope&) = delete;

    private:
        AccessTrace* trace_ = nullptr;
        std::string previous_resource_;
        std::string previous_source_kind_;
        bool active_ = false;
        OriginMark previous_origin_;
    };

    static const std::vector<std::string>& not_covered();

private:
    mutable std::mutex mutex_;
    std::atomic<bool> enabled_{false};
    std::vector<AccessEvent> events_;
    std::size_t max_events_ = 0;
    std::size_t payload_bytes_ = 0;
    static std::size_t source_bytes(const AccessSource& source) noexcept;
    static bool charge_payload(std::size_t& used, std::size_t bytes) noexcept {
        if (bytes > kPayloadLimit - used) {
            used = kPayloadLimit;
            return false;
        }
        used += bytes;
        return true;
    }
    std::uint64_t dropped_events_ = 0;
    // Keep the same adjacent method-read/call folding in the omission count.
    const void* dropped_method_owner_ = nullptr;
    std::string dropped_method_name_;
    std::uint64_t seq_ = 0;
    std::uint64_t generation_ = 0;
    std::uint64_t next_object_id_ = 0;
    std::unordered_map<const void*, std::uint64_t> object_ids_;
    std::string current_resource_;
    std::string current_source_kind_ = "unknown";
    // Only accessed under the context operation guard / isolate locker.
    v8::Isolate* origin_isolate_ = nullptr;
    std::unordered_set<int> runtime_script_ids_;
    OriginMark origin_;
    struct PendingSetterPassthrough {
        const void* identity = nullptr;
        std::string member;
        int script_id = 0;
        int line = -1;
        int column = -1;
    };
    PendingSetterPassthrough pending_setter_;
    int user_stack_depth() noexcept;
    // Per-drain, bounded cache keyed by V8 script id and UTF-16 source offset.
    std::unordered_map<std::uint64_t, FrameRef> frame_cache_;
    std::size_t frame_cache_bytes_ = 0;
    FrameRef copy_frame(v8::Local<v8::StackFrame> frame);
    AccessSource capture_source(bool detailed, v8::Local<v8::StackTrace> stack = {}) noexcept;

    struct ObservedPromise {
        v8::Global<v8::Promise> handle;
        AsyncAccessEvent event;
    };
    static constexpr std::size_t kAsyncLimit = 1000;
    std::vector<ObservedPromise> pending_promises_;
    std::vector<ObservedPromise> rejection_candidates_;
    std::vector<AsyncAccessEvent> callback_errors_;
    std::uint64_t dropped_async_events_ = 0;
    std::size_t async_bytes_ = 0;
    static std::size_t async_origin_bytes(const AsyncAccessEvent& event) noexcept;
    bool retain_async_result(const AsyncAccessEvent& event) noexcept;
    void observe_return(std::uint64_t seq, v8::Local<v8::Promise> promise) noexcept;
    void drain_async(AccessSnapshot& snapshot) noexcept;
};

// Recover the Page-owned trace from the isolate embedder slot. Returns nullptr
// for a bare JSContext (no Page) or a missing context.
AccessTrace* access_trace_from_isolate(v8::Isolate* isolate);

}  // namespace iv8
