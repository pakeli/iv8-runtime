#include "iv8/access_trace.h"

#include <algorithm>
#include <utility>

#include "iv8/access_origin.h"
#include "iv8/access_summary.h"

namespace iv8 {
namespace {

const char* promise_state(v8::Promise::PromiseState state) {
    switch (state) {
        case v8::Promise::kPending: return "pending";
        case v8::Promise::kFulfilled: return "fulfilled";
        case v8::Promise::kRejected: return "rejected";
    }
    return "unknown";
}

}  // namespace

std::size_t AccessTrace::async_origin_bytes(const AsyncAccessEvent& event) noexcept {
    return event.object_type.size() + event.label.size() + event.member.size() +
        event.member_kind.size() + event.source_kind.size() + event.resource_name.size() +
        event.kind.size() + source_bytes(event.source);
}

bool AccessTrace::retain_async_result(const AsyncAccessEvent& event) noexcept {
    // An error can replace both the resource and stack saved at the issuing site.
    const auto bytes = event.outcome.size() + summary_bytes(event.value_summary) +
        event.value_type.size() + event.exception_name.size() + event.exception_message.size() +
        event.exception_location.size() + event.exception_stack.size() + source_bytes(event.source) +
        (event.origin_seq ? 0 : event.resource_name.size());
    if (charge_payload(async_bytes_, bytes)) return true;
    ++dropped_async_events_;
    return false;
}

void AccessTrace::reset_async() noexcept {
    frame_cache_.clear();
    frame_cache_bytes_ = 0;
    pending_promises_.clear();
    rejection_candidates_.clear();
    callback_errors_.clear();
    dropped_async_events_ = 0;
    async_bytes_ = 0;
}

void AccessTrace::observe_return(std::uint64_t seq, v8::Local<v8::Promise> promise) noexcept {
    if (!enabled() || !origin_isolate_) return;
    try {
        const auto state = promise_state(promise->State());
        AsyncAccessEvent origin;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            // A nested getter may have appended events before this return.
            for (auto it = events_.rbegin(); it != events_.rend() && it->seq >= seq; ++it) {
                if (it->seq != seq) continue;
                if (it->operation != "call" && it->operation != "get") return;
                it->promise_state = state;
                origin.source.location = it->source.location;
                origin.origin_seq = seq;
                origin.generation = it->generation;
                origin.object_id = it->object_id;
                origin.object_type = it->object_type;
                origin.label = it->label;
                origin.member = it->member;
                origin.member_kind = it->member_kind;
                origin.source_kind = it->source_kind;
                origin.resource_name = it->resource_name;
                origin.kind = "promise";
                break;
            }
        }
        if (!origin.origin_seq) return;
        if (pending_promises_.size() >= kAsyncLimit || async_bytes_ == kPayloadLimit) {
            ++dropped_async_events_;
            return;
        }
        // A rejection can outlive this script. Keep its bounded issuing
        // stack as a fallback for reasons without an engine error stack.
        if (promise->State() != v8::Promise::kFulfilled) {
            origin.source.frames = capture_source(true).frames;
        }
        if (!charge_payload(async_bytes_, async_origin_bytes(origin))) {
            ++dropped_async_events_;
            return;
        }
        pending_promises_.push_back({v8::Global<v8::Promise>(origin_isolate_, promise),
                                     std::move(origin)});
    } catch (...) {
        ++dropped_async_events_;
    }
}

void AccessTrace::observe_rejection(v8::Local<v8::Promise> promise) noexcept {
    if (!enabled() || !origin_isolate_ || promise.IsEmpty()) return;
    try {
        // The rejection callback can precede the native call's return. Wait
        // for the batch boundary to check handlers and correlate host returns.
        if (rejection_candidates_.size() >= kAsyncLimit || async_bytes_ == kPayloadLimit) {
            ++dropped_async_events_;
            return;
        }
        AsyncAccessEvent event;
        event.generation = generation_;
        event.source_kind = current_source_kind_;
        event.resource_name = current_resource_;
        event.kind = "unhandled_rejection";
        event.source = capture_source(true);
        if (!charge_payload(async_bytes_, async_origin_bytes(event))) {
            ++dropped_async_events_;
            return;
        }
        rejection_candidates_.push_back({v8::Global<v8::Promise>(origin_isolate_, promise),
                                         std::move(event)});
    } catch (...) {
        ++dropped_async_events_;
    }
}

void AccessTrace::record_callback_error(std::string_view kind, v8::Local<v8::Value> error,
                                        v8::Local<v8::Message> message) noexcept {
    if (!enabled() || !origin_isolate_ || error.IsEmpty()) return;
    try {
        if (callback_errors_.size() >= kAsyncLimit || async_bytes_ == kPayloadLimit) {
            ++dropped_async_events_;
            return;
        }
        v8::HandleScope handles(origin_isolate_);
        v8::TryCatch diagnostic(origin_isolate_);
        auto runtime = access_runtime_scope(origin_isolate_);
        AsyncAccessEvent event;
        event.generation = generation_;
        event.kind = kind;
        event.outcome = "threw";
        event.source_kind = current_source_kind_;
        event.resource_name = current_resource_;
        if (!charge_payload(async_bytes_, async_origin_bytes(event))) {
            ++dropped_async_events_;
            return;
        }
        access_async_error_details(origin_isolate_, error, message, event);
        if (retain_async_result(event)) callback_errors_.push_back(std::move(event));
    } catch (...) {
        ++dropped_async_events_;
    }
}

void AccessTrace::drain_async(AccessSnapshot& snapshot) noexcept {
    auto* isolate = origin_isolate_;
    if (!isolate) return;
    snapshot.async_events = std::move(callback_errors_);
    callback_errors_.clear();
    if (!pending_promises_.empty() || !rejection_candidates_.empty()) {
        try {
            v8::HandleScope handles(isolate);
            v8::TryCatch diagnostic(isolate);
            auto runtime = access_runtime_scope(isolate);
            auto context = isolate->GetCurrentContext();
            v8::Local<v8::Set> reported;
            for (auto& item : pending_promises_) {
                if (item.handle.IsEmpty()) {
                    ++dropped_async_events_;
                    continue;
                }
                auto promise = item.handle.Get(isolate);
                auto state = promise->State();
                if (state == v8::Promise::kPending) {
                    // Never keep a pending Promise or its reaction graph alive
                    // across operations just to observe a future result.
                    if (!item.handle.IsWeak()) item.handle.SetWeak();
                    continue;
                }
                auto result = promise->Result();
                item.event.outcome = promise_state(state);
                if (state == v8::Promise::kRejected) {
                    item.event.unhandled = !promise->HasHandler();
                    if (item.event.unhandled && !rejection_candidates_.empty()) {
                        if (reported.IsEmpty()) reported = v8::Set::New(isolate);
                        if (reported->Add(context, promise).IsEmpty()) ++dropped_async_events_;
                    }
                    if (async_bytes_ < kPayloadLimit) {
                        access_async_error_details(isolate, result, {}, item.event);
                    }
                } else if (async_bytes_ < kPayloadLimit) {
                    item.event.source.frames.clear();
                    item.event.value_summary = access_value_summary(isolate, result);
                    item.event.value_type = access_host_type(result);
                }
                if (retain_async_result(item.event)) {
                    snapshot.async_events.push_back(std::move(item.event));
                }
                item.handle.Reset();
            }
            std::erase_if(pending_promises_, [](const ObservedPromise& item) {
                return item.handle.IsEmpty();
            });
            for (auto& item : rejection_candidates_) {
                auto promise = item.handle.Get(isolate);
                if (promise->HasHandler() || promise->State() != v8::Promise::kRejected) continue;
                if (!reported.IsEmpty() && reported->Has(context, promise).FromMaybe(false)) continue;
                if (async_bytes_ == kPayloadLimit) {
                    ++dropped_async_events_;
                    continue;
                }
                item.event.outcome = "rejected";
                item.event.unhandled = true;
                access_async_error_details(isolate, promise->Result(), {}, item.event);
                if (retain_async_result(item.event)) {
                    snapshot.async_events.push_back(std::move(item.event));
                }
            }
        } catch (...) {
            // On a metadata failure release any remaining strong handles.
            dropped_async_events_ += pending_promises_.size() + rejection_candidates_.size();
            pending_promises_.clear();
        }
        rejection_candidates_.clear();
    }
    snapshot.pending_promises = pending_promises_.size();
    snapshot.dropped_async_events = std::exchange(dropped_async_events_, 0);
    // Only still-pending observations survive a drain. Their issuing metadata
    // occupies space in the next batch, even if nothing settles for many turns.
    async_bytes_ = 0;
    for (const auto& item : pending_promises_) {
        charge_payload(async_bytes_, async_origin_bytes(item.event));
    }
}

}  // namespace iv8
