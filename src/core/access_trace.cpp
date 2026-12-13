#include "iv8/access_trace.h"

#include <algorithm>
#include <iterator>
#include <limits>
#include <utility>

#include "iv8/context_host.h"
#include "iv8/v8_headers.h"

namespace iv8 {

namespace {

constexpr std::size_t kEventLimit = 16384;

const char* operation_name(AccessOperation operation) {
    switch (operation) {
        case AccessOperation::kGet:
            return "get";
        case AccessOperation::kSet:
            return "set";
        case AccessOperation::kSetAttempt:
            return "set_attempt";
        case AccessOperation::kCall:
            return "call";
        case AccessOperation::kGetProbe:
            return "get_probe";
        case AccessOperation::kGetMethod:
            return "get_method";
        case AccessOperation::kHas:
            return "has";
        case AccessOperation::kDelete:
            return "delete";
        case AccessOperation::kOwnKeys:
            return "own_keys";
        case AccessOperation::kGetOwnPropertyDescriptor:
            return "get_own_property_descriptor";
        case AccessOperation::kDefineProperty:
            return "define_property";
    }
    return "unknown";
}

}  // namespace

std::size_t AccessTrace::source_bytes(const AccessSource& source) noexcept {
    // Charge each use even for a shared frame. It can be printed many times.
    const auto frame_bytes = [](const FrameRef& frame) -> std::size_t {
        return frame ? frame->script_name.size() + frame->function_name.size() : 0;
    };
    auto bytes = frame_bytes(source.location);
    for (const auto& frame : source.frames) bytes += frame_bytes(frame);
    return bytes;
}

void AccessTrace::enable_debug() {
    reset_async();
    std::lock_guard<std::mutex> lock(mutex_);
    max_events_ = kEventLimit;
    payload_bytes_ = 0;
    dropped_events_ = 0;
    dropped_method_owner_ = nullptr;
    seq_ = 0;
    events_.clear();
    current_resource_.clear();
    current_source_kind_ = "unknown";
    pending_setter_ = {};
    enabled_.store(true, std::memory_order_release);
}

void AccessTrace::disable_debug() noexcept {
    reset_async();
    enabled_.store(false, std::memory_order_release);
    try {
        std::lock_guard<std::mutex> lock(mutex_);
        events_.clear();
        payload_bytes_ = 0;
        dropped_events_ = 0;
        dropped_method_owner_ = nullptr;
        pending_setter_ = {};
    } catch (...) {
    }
}

void AccessTrace::begin_generation(std::uint64_t generation) noexcept {
    try {
        std::lock_guard<std::mutex> lock(mutex_);
        generation_ = generation;
        object_ids_.clear();
        dropped_method_owner_ = nullptr;
        current_resource_.clear();
        current_source_kind_ = "unknown";
        origin_isolate_ = nullptr;
        runtime_script_ids_.clear();
        frame_cache_.clear();
        frame_cache_bytes_ = 0;
        origin_ = {};
        pending_setter_ = {};
    } catch (...) {
        // Lifecycle setup must never throw.
    }
}

void AccessTrace::forget_identity(const void* identity) noexcept {
    if (identity == nullptr) {
        return;
    }
    try {
        std::lock_guard<std::mutex> lock(mutex_);
        object_ids_.erase(identity);
        if (dropped_method_owner_ == identity) dropped_method_owner_ = nullptr;
    } catch (...) {
    }
}

void AccessTrace::bind_isolate(v8::Isolate* isolate) noexcept {
    origin_isolate_ = isolate;
}

void AccessTrace::mark_setter_passthrough(const void* identity,
                                          std::string_view member) noexcept {
    if (identity == nullptr || origin_isolate_ == nullptr ||
        !enabled_.load(std::memory_order_acquire)) {
        return;
    }
    try {
        int script_id = 0;
        int line = -1;
        int column = -1;
        const auto stack = v8::StackTrace::CurrentStackTrace(
            origin_isolate_, 1, v8::StackTrace::kDetailed);
        if (!stack.IsEmpty() && stack->GetFrameCount() > 0) {
            const auto frame = stack->GetFrame(origin_isolate_, 0);
            script_id = frame->GetScriptId();
            line = frame->GetLineNumber();
            column = frame->GetColumn();
        }
        pending_setter_ = {identity, std::string(member), script_id, line, column};
    } catch (...) {
        pending_setter_ = {};
    }
}

bool AccessTrace::consume_setter_passthrough(const void* identity,
                                             std::string_view member) noexcept {
    if (pending_setter_.identity == nullptr) {
        return false;
    }
    if (origin_isolate_ == nullptr || !enabled_.load(std::memory_order_acquire)) {
        pending_setter_ = {};
        return false;
    }
    int script_id = 0;
    int line = -1;
    int column = -1;
    const auto stack = v8::StackTrace::CurrentStackTrace(
        origin_isolate_, 1, v8::StackTrace::kDetailed);
    if (!stack.IsEmpty() && stack->GetFrameCount() > 0) {
        const auto frame = stack->GetFrame(origin_isolate_, 0);
        script_id = frame->GetScriptId();
        line = frame->GetLineNumber();
        column = frame->GetColumn();
    }
    const bool matched = pending_setter_.identity == identity &&
                         pending_setter_.member == member &&
                         pending_setter_.script_id == script_id &&
                         pending_setter_.line == line &&
                         pending_setter_.column == column;
    pending_setter_ = {};
    return matched;
}

void AccessTrace::register_runtime_script(int script_id) {
    runtime_script_ids_.insert(script_id);
}

int AccessTrace::user_stack_depth() noexcept {
    if (origin_isolate_ == nullptr) return 0;
    int frame_limit = 32;
    for (;;) {
        const auto stack = v8::StackTrace::CurrentStackTrace(origin_isolate_,
            frame_limit, v8::StackTrace::kScriptId);
        if (stack.IsEmpty()) return -1;
        if (stack->GetFrameCount() < frame_limit) {
            int depth = 0;
            for (int index = 0; index < stack->GetFrameCount(); ++index) {
                const int script_id = stack->GetFrame(origin_isolate_, index)->GetScriptId();
                if (script_id > 0 && !runtime_script_ids_.contains(script_id)) ++depth;
            }
            return depth;
        }
        if (frame_limit > std::numeric_limits<int>::max() / 2) return -1;
        frame_limit *= 2;
    }
}

bool AccessTrace::user_entry() noexcept {
    if (origin_isolate_ == nullptr) return true;  // standalone trace stores
    const int current_script = v8::StackTrace::CurrentScriptId(origin_isolate_);
    if (!origin_.runtime_bridge && runtime_script_ids_.contains(current_script)) return false;
    if (origin_.runtime_depth < 0) return origin_.user_entry || current_script > 0;
    const int depth = user_stack_depth();
    // Failed diagnostics must not silently hide a user's API use.
    return depth < 0 || depth > origin_.runtime_depth;
}

AccessTrace::OriginMark AccessTrace::enter_origin(
    v8::Isolate* isolate, AccessOriginKind kind) noexcept {
    const auto previous = origin_;
    if (isolate != origin_isolate_) return previous;
    if (kind == AccessOriginKind::kRuntime) {
        origin_ = {user_stack_depth(), false, false};
    } else if (kind == AccessOriginKind::kUser) {
        origin_ = {-1, true, true};
    } else {
        origin_.runtime_bridge = true;
    }
    return previous;
}

void AccessTrace::restore_origin(OriginMark mark) noexcept {
    origin_ = mark;
}

AccessTrace::OriginScope::OriginScope(AccessTrace* trace, v8::Isolate* isolate,
                                     AccessOriginKind kind) noexcept {
    if (trace != nullptr && trace->enabled()) {
        trace_ = trace;
        previous_ = trace->enter_origin(isolate, kind);
    }
}

AccessTrace::OriginScope::~OriginScope() noexcept {
    if (trace_ != nullptr) trace_->restore_origin(previous_);
}

std::uint64_t AccessTrace::record(
    const void* identity, std::string_view object_type,
    std::string_view label, std::string_view member, AccessOperation operation,
    std::string_view resolution, std::string_view member_kind) noexcept {
    if (identity == nullptr || !enabled_.load(std::memory_order_acquire)) {
        return 0;
    }
    if (!user_entry()) return 0;
    const bool detail = operation == AccessOperation::kSetAttempt ||
        ((operation == AccessOperation::kGetProbe || operation == AccessOperation::kGet) &&
         resolution == "missing");
    auto source = capture_source(detail);
    try {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!enabled_.load(std::memory_order_relaxed)) {
            return 0;
        }
        const std::string_view operation_text = operation_name(operation);
        const auto bytes = object_type.size() + label.size() + member.size() +
            member_kind.size() + operation_text.size() + sizeof("enter") - 1 +
            resolution.size() + current_resource_.size() + current_source_kind_.size() +
            source_bytes(source);
        if (events_.size() >= max_events_ || !charge_payload(payload_bytes_, bytes)) {
            // A HostObject method read normally turns into the adjacent call.
            // Once full, there is no retained entry to promote, so count those
            // two callbacks as one omitted event as well.
            const auto* previous = std::exchange(dropped_method_owner_, nullptr);
            if (operation == AccessOperation::kCall && identity == previous &&
                dropped_method_name_ == member) return 0;
            if (operation == AccessOperation::kGetMethod) {
                dropped_method_name_ = member;
                dropped_method_owner_ = identity;
            }
            ++dropped_events_;
            return 0;
        }
        dropped_method_owner_ = nullptr;

        std::uint64_t object_id = 0;
        const auto found = object_ids_.find(identity);
        if (found == object_ids_.end()) {
            object_id = ++next_object_id_;
            object_ids_.emplace(identity, object_id);
        } else {
            object_id = found->second;
        }

        AccessEvent event;
        event.source = std::move(source);
        event.seq = ++seq_;
        event.generation = generation_;
        event.object_id = object_id;
        event.object_type = std::string(object_type);
        event.label = std::string(label);
        event.member = std::string(member);
        event.member_kind = std::string(member_kind);
        event.operation = operation_text;
        event.phase = "enter";
        event.resolution = resolution;
        event.resource_name = current_resource_;
        event.source_kind = current_source_kind_;
        const std::uint64_t retained_seq = event.seq;
        events_.push_back(std::move(event));
        return retained_seq;
    } catch (...) {
        try {
            std::lock_guard<std::mutex> lock(mutex_);
            ++dropped_events_;
        } catch (...) {
            // Tracing must never surface an allocation/lock failure to JS.
        }
        return 0;
    }
}

std::uint64_t AccessTrace::promote_last_method_read(
    const void* identity, std::string_view member) noexcept {
    if (identity == nullptr || !enabled_.load(std::memory_order_acquire)) {
        return 0;
    }
    if (!user_entry()) return 0;
    // A cached reference may be invoked in a different file from its read.
    auto source = capture_source(false);
    try {
        std::lock_guard<std::mutex> lock(mutex_);
        if (events_.empty() || dropped_events_ != 0) {
            return 0;
        }
        AccessEvent& last = events_.back();
        if (last.operation != "get_method" || last.member != member) {
            return 0;
        }
        const auto found = object_ids_.find(identity);
        if (found == object_ids_.end() || last.object_id != found->second) {
            return 0;
        }
        const auto old_bytes = source_bytes(last.source) + last.resource_name.size() +
            last.source_kind.size();
        const auto new_bytes = source_bytes(source) + current_resource_.size() +
            current_source_kind_.size();
        if (new_bytes > old_bytes &&
            !charge_payload(payload_bytes_, new_bytes - old_bytes)) return 0;
        last.operation = "call";
        last.source = std::move(source);
        last.resource_name = current_resource_;
        last.source_kind = current_source_kind_;
        return last.seq;
    } catch (...) {
        return 0;
    }
}

void AccessTrace::complete(std::uint64_t seq, AccessCompletion completion,
                           v8::Local<v8::Value> result) noexcept {
    if (seq == 0 || completion.outcome.empty()) {
        return;
    }
    const bool promise = completion.outcome == "returned" && !result.IsEmpty() &&
        result->IsPromise();
    // A failed operation is only known at completion. Snapshot while the
    // original caller is still on the stack, before taking the event lock.
    AccessSource failure;
    if (completion.outcome == "threw" || completion.outcome == "rejected") {
        failure = capture_source(true);
    }
    try {
        std::unique_lock<std::mutex> lock(mutex_);
        // Completion normally follows the enter event immediately, but nested
        // host accesses can append events in between; search backwards by seq.
        for (auto it = events_.rbegin(); it != events_.rend(); ++it) {
            if (it->seq < seq) {
                break;
            }
            if (it->seq != seq) {
                continue;
            }
            // A nested host call can finish first. Check the remaining budget
            // at completion and remove only this entry, never another event.
            auto bytes = source_bytes(failure) + completion.outcome.size() +
                summary_bytes(completion.value_summary) + completion.value_type.size() +
                summary_bytes(completion.return_summary) + completion.return_type.size() +
                summary_bytes(completion.receiver_summary) + completion.receiver_type.size() +
                completion.receiver_label.size() + completion.exception_name.size() +
                completion.exception_message.size() + completion.exception_stack.size() +
                completion.exception_location.size();
            // Charge positional storage too, including empty type slots.
            bytes += sizeof(std::string) * (completion.argument_types.size() +
                                            completion.argument_summaries.size());
            for (const auto& type : completion.argument_types) bytes += type.size();
            for (const auto& text : completion.argument_summaries) bytes += summary_bytes(text);
            if (promise) bytes += sizeof("fulfilled") - 1;
            if (it->operation == "set" && completion.outcome == "rejected") {
                bytes += sizeof("set_attempt") + sizeof("rejected");
            }
            if (!charge_payload(payload_bytes_, bytes)) {
                events_.erase(std::next(it).base());
                ++dropped_events_;
                return;
            }
            if (!failure.frames.empty()) {
                it->source.frames = std::move(failure.frames);
                if (!it->source.location) it->source.location = std::move(failure.location);
            }
            // Reflect.set can report a rejection even for absent keys on a
            // non-extensible object. Do not invent a read-only descriptor.
            if (it->operation == "set" && completion.outcome == "rejected") {
                it->operation = "set_attempt";
                it->resolution = "rejected";
            }
            it->outcome = std::move(completion.outcome);
            it->value_summary = std::move(completion.value_summary);
            it->value_type = std::move(completion.value_type);
            it->argument_count = completion.argument_count;
            it->argument_summaries = std::move(completion.argument_summaries);
            it->argument_types = std::move(completion.argument_types);
            it->return_summary = std::move(completion.return_summary);
            it->return_type = std::move(completion.return_type);
            it->receiver_summary = std::move(completion.receiver_summary);
            it->receiver_type = std::move(completion.receiver_type);
            it->receiver_label = std::move(completion.receiver_label);
            it->exception_name = std::move(completion.exception_name);
            it->exception_message = std::move(completion.exception_message);
            it->exception_stack = std::move(completion.exception_stack);
            it->exception_location = std::move(completion.exception_location);
            // Never publish a settlement for a dropped synchronous call.
            lock.unlock();
            if (promise) observe_return(seq, result.As<v8::Promise>());
            return;
        }
    } catch (...) {
        // Completion metadata is best-effort; never surface failures to JS.
    }
}

AccessSnapshot AccessTrace::drain() {
    AccessSnapshot snapshot;
    if (enabled()) drain_async(snapshot);
    frame_cache_.clear();
    frame_cache_bytes_ = 0;
    std::lock_guard<std::mutex> lock(mutex_);
    snapshot.enabled = enabled_.load(std::memory_order_acquire);
    snapshot.generation = generation_;
    snapshot.max_events = max_events_;
    snapshot.dropped_events = dropped_events_;
    snapshot.events = std::move(events_);
    events_.clear();
    payload_bytes_ = 0;
    dropped_events_ = 0;
    dropped_method_owner_ = nullptr;
    return snapshot;
}

AccessTrace::SourceScope::SourceScope(AccessTrace* trace, std::string resource,
                                      std::string source_kind) noexcept
    : trace_(trace) {
    if (trace_ == nullptr) {
        return;
    }
    try {
        std::lock_guard<std::mutex> lock(trace_->mutex_);
        previous_resource_ = std::move(trace_->current_resource_);
        previous_source_kind_ = std::move(trace_->current_source_kind_);
        trace_->current_resource_ = std::move(resource);
        trace_->current_source_kind_ = std::move(source_kind);
        previous_origin_ = trace_->origin_;
        // Runtime bootstrap is scoped separately from target eval/HTML scripts.
        // Capturing stack metadata is done before/after recording, never under
        // the event-store lock.
        trace_->origin_ = trace_->current_source_kind_ == "internal"
            ? OriginMark{0, false, false} : OriginMark{-1, true, false};
        active_ = true;
    } catch (...) {
        active_ = false;
    }
}

AccessTrace::SourceScope::~SourceScope() noexcept {
    if (trace_ == nullptr || !active_) {
        return;
    }
    try {
        std::lock_guard<std::mutex> lock(trace_->mutex_);
        trace_->current_resource_ = std::move(previous_resource_);
        trace_->current_source_kind_ = std::move(previous_source_kind_);
        trace_->origin_ = previous_origin_;
    } catch (...) {
        // Destructors must not throw during eval unwinding.
    }
}

const std::vector<std::string>& AccessTrace::not_covered() {
    static const std::vector<std::string> gaps = {
        "remaining performance/crypto/Storage property reads (their native method calls and performance.timeOrigin are covered)",
        "unmapped window/global data properties (the 49 PRES-03 Window entries are traced)",
        "permission-status missing probes/onchange and MediaQueryList onchange/missing probes",
        "symbol lookups on plain uninstrumented prototypes and dynamic Proxy prototype chains",
        "user-created plain JS objects",
        "raw `in` operator on `window` and shared interface prototypes (`in` on host instances and Reflect.has / Object.hasOwn / hasOwnProperty across window, prototypes, and instances are covered)",
        "direct read-only writes on plain objects without a native setter interceptor",
        "exact settlement timestamps, arbitrary handled JS Promise chains and callback paths without error hooks",
        "locations without a named V8 user frame and complete asynchronous parent chains",
    };
    return gaps;
}

AccessTrace* access_trace_from_isolate(v8::Isolate* isolate) {
    if (isolate == nullptr) {
        return nullptr;
    }
    auto* state =
        static_cast<ContextState*>(isolate->GetData(kIsolateStateSlot));
    return state != nullptr ? state->access_trace() : nullptr;
}

}  // namespace iv8
