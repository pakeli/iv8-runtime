#include "iv8/access_trace.h"

#include <memory>
#include <string>
#include <utility>

namespace iv8 {
namespace {

constexpr int kUserFrameLimit = 5;
constexpr int kScanLimit = 32;
constexpr std::size_t kCachedSites = 4096;

std::string frame_text(v8::Isolate* isolate, v8::Local<v8::Value> value) {
    if (value.IsEmpty() || !value->IsString()) return {};
    v8::String::Utf8Value text(isolate, value);
    return *text ? std::string(*text, static_cast<std::size_t>(text.length())) : std::string();
}

}  // namespace

FrameRef AccessTrace::copy_frame(v8::Local<v8::StackFrame> frame) {
    if (frame.IsEmpty() || !frame->IsUserJavaScript()) return {};
    const auto script_id = frame->GetScriptId();
    if (script_id <= 0 || runtime_script(script_id)) return {};
    const auto offset = frame->GetSourcePosition();
    const auto key = (static_cast<std::uint64_t>(script_id) << 32) |
                     static_cast<std::uint32_t>(offset);
    if (offset >= 0) {
        const auto found = frame_cache_.find(key);
        if (found != frame_cache_.end()) return found->second;
    }

    auto site = std::make_shared<AccessFrame>();
    site->script_id = script_id;
    auto location = frame->GetLocation();
    site->line = location.GetLineNumber() + 1;
    site->column = location.GetColumnNumber() + 1;
    site->script_name = frame_text(origin_isolate_, frame->GetScriptNameOrSourceURL());
    site->function_name = frame_text(origin_isolate_, frame->GetFunctionName());
    if (offset >= 0 && frame_cache_.size() < kCachedSites &&
        charge_payload(frame_cache_bytes_, site->script_name.size() + site->function_name.size())) {
        frame_cache_.emplace(key, site);
    }
    return site;
}

AccessSource AccessTrace::capture_source(bool detailed, v8::Local<v8::StackTrace> stack) noexcept {
    if (!enabled() || !origin_isolate_) return {};
    try {
        v8::HandleScope handles(origin_isolate_);
        v8::TryCatch diagnostic(origin_isolate_);
        const bool current = stack.IsEmpty();
        int limit = detailed ? kUserFrameLimit : 1;
        AccessSource source;
        for (;;) {
            if (current) {
                stack = v8::StackTrace::CurrentStackTrace(origin_isolate_, limit, v8::StackTrace::kDetailed);
            }
            if (stack.IsEmpty()) return {};
            const int count = stack->GetFrameCount();
            source = {};
            for (int index = 0; index < count && index < kScanLimit; ++index) {
                auto site = copy_frame(stack->GetFrame(origin_isolate_, index));
                if (!site) continue;
                // An anonymous user script is still the caller. Do not borrow
                // the file or position of a named parent when the name is absent.
                if (!source.location) source.location = site;
                if (!detailed) return source;
                source.frames.push_back(std::move(site));
                if (source.frames.size() == kUserFrameLimit) return source;
            }
            if (!current || count < limit || limit == kScanLimit) return source;
            // A runtime bridge occupied some of the initial slots.
            limit = kScanLimit;
        }
    } catch (...) {
        return {};
    }
}

void AccessTrace::capture_async_source(AsyncAccessEvent& event,
                                       v8::Local<v8::StackTrace> stack,
                                       v8::Local<v8::Message> message) noexcept {
    if (!enabled() || !origin_isolate_) return;
    try {
        AccessSource failure;
        if (!stack.IsEmpty()) failure = capture_source(true, stack);
        // A callback may throw a primitive, for which V8 can supply the throw
        // site in a Message without a retained Error stack.
        if (!message.IsEmpty() && !event.origin_seq) {
            const auto script_id = message->GetScriptOrigin().ScriptId();
            if (script_id > 0 && !runtime_script(script_id)) {
                auto context = origin_isolate_->GetCurrentContext();
                auto site = std::make_shared<AccessFrame>();
                site->script_id = script_id;
                site->script_name = frame_text(origin_isolate_, message->GetScriptResourceName());
                site->line = message->GetLineNumber(context).FromMaybe(0);
                site->column = message->GetStartColumn(context).FromMaybe(-1) + 1;
                if (site->line > 0 && site->column > 0 && !site->script_name.empty()) {
                    if (!failure.location || failure.location->script_id != site->script_id ||
                        failure.location->line != site->line || failure.location->column != site->column) {
                        failure.location = site;
                    }
                }
            }
        }
        // Settlements retain the original API site, including across drains.
        if (!event.origin_seq && failure.location) event.source.location = failure.location;
        if (!failure.frames.empty()) event.source.frames = std::move(failure.frames);
    } catch (...) {
        // Location metadata must never replace an observed error.
    }
}

}  // namespace iv8
