#include "iv8/access_summary.h"

#include <algorithm>
#include <cstdio>
#include <utility>

#include "iv8/host_object.h"

namespace iv8 {

namespace {

// Only primitive/type inspection is performed here: no toString/valueOf,
// property Get, or other user code can run while producing metadata.
constexpr int kMaxExceptionBytes = 4096;

std::string summarize_string(v8::Isolate* isolate,
                             v8::Local<v8::String> value) {
    const int utf8_length = value->Utf8Length(isolate);
    // Do not materialize a value that cannot fit even by itself.
    if (static_cast<std::size_t>(utf8_length) > AccessTrace::kPayloadLimit) {
        return AccessTrace::kOversizeSummary;
    }
    std::string summary = "string:" + std::to_string(utf8_length) + ":";
    v8::String::Utf8Value utf8(isolate, value);
    if (*utf8 == nullptr) {
        summary += "...";
        return summary;
    }
    const std::size_t length = static_cast<std::size_t>(utf8.length());
    const auto* bytes = reinterpret_cast<const unsigned char*>(*utf8);
    for (std::size_t i = 0; i < length; ++i) {
        const unsigned char c = bytes[i];
        switch (c) {
            case '\\':
                summary += "\\\\";
                break;
            case '\n':
                summary += "\\n";
                break;
            case '\r':
                summary += "\\r";
                break;
            case '\t':
                summary += "\\t";
                break;
            default:
                if (c < 0x20 || c == 0x7f) {
                    char escaped[8];
                    std::snprintf(escaped, sizeof(escaped), "\\x%02x", c);
                    summary += escaped;
                } else {
                    summary += static_cast<char>(c);
                }
                break;
        }
        if (summary.size() > AccessTrace::kPayloadLimit) return AccessTrace::kOversizeSummary;
    }
    return summary;
}

std::string copy_string(v8::Isolate* isolate, v8::Local<v8::String> value,
                        std::size_t max_bytes = kMaxExceptionBytes) {
    if (value.IsEmpty()) {
        return std::string();
    }
    v8::String::Utf8Value utf8(isolate, value);
    if (*utf8 == nullptr) {
        return std::string();
    }
    const std::size_t length = static_cast<std::size_t>(utf8.length());
    std::size_t cut = std::min(length, max_bytes);
    if (cut < length) {
        while (cut > 0 &&
               (static_cast<unsigned char>((*utf8)[cut]) & 0xC0) == 0x80) {
            --cut;
        }
    }
    std::string out(*utf8, cut);
    if (cut < length) {
        out += "...";
    }
    return out;
}

std::string property_text(v8::Isolate* isolate, v8::Local<v8::Value> value) {
    if (!value.IsEmpty() && value->IsString()) {
        return copy_string(isolate, value.As<v8::String>());
    }
    return std::string();
}

std::string render_stack(v8::Isolate* isolate,
                         v8::Local<v8::StackTrace> stack) {
    if (stack.IsEmpty()) {
        return std::string();
    }
    std::string out;
    const int count = stack->GetFrameCount();
    for (int i = 0; i < count; ++i) {
        v8::Local<v8::StackFrame> frame = stack->GetFrame(isolate, i);
        if (frame.IsEmpty()) {
            continue;
        }
        std::string function = property_text(isolate, frame->GetFunctionName());
        if (function.empty()) {
            function = "<anonymous>";
        }
        std::string script =
            property_text(isolate, frame->GetScriptNameOrSourceURL());
        if (script.empty()) {
            script = "<unknown>";
        }
        out += "    at " + function + " (" + script + ":" +
               std::to_string(frame->GetLineNumber()) + ":" +
               std::to_string(frame->GetColumn()) + ")\n";
        if (out.size() >= static_cast<std::size_t>(kMaxExceptionBytes)) {
            out += "...";
            break;
        }
    }
    return out;
}

// Error.name is often inherited. Only read string data descriptors on
// ordinary objects. In particular never materialize stack or call a getter.
std::string error_data_string(v8::Isolate* isolate, v8::Local<v8::Context> context,
                              v8::Local<v8::Object> object, v8::Local<v8::String> key) {
    for (int depth = 0; depth < 20; ++depth) {
        if (object->IsProxy() || object->HasNamedLookupInterceptor() ||
            object->InternalFieldCount() != 0) return {};
        v8::Local<v8::Value> descriptor;
        if (!object->GetOwnPropertyDescriptor(context, key).ToLocal(&descriptor)) return {};
        if (descriptor->IsObject()) {
            auto fields = descriptor.As<v8::Object>();
            auto field = v8::String::NewFromUtf8Literal(isolate, "value");
            v8::Local<v8::Value> value;
            if (!fields->HasOwnProperty(context, field).FromMaybe(false) ||
                !fields->Get(context, field).ToLocal(&value)) return {};
            return property_text(isolate, value);
        }
        auto parent = object->GetPrototype();
        if (!parent->IsObject()) return {};
        object = parent.As<v8::Object>();
    }
    return {};
}

}  // namespace

void access_async_error_details(v8::Isolate* isolate, v8::Local<v8::Value> error,
                                v8::Local<v8::Message> message, AsyncAccessEvent& event) {
    auto context = isolate->GetCurrentContext();
    event.value_summary = access_value_summary(isolate, error);
    event.value_type = access_host_type(error);
    v8::Local<v8::StackTrace> stack;
    if (error->IsNativeError() && !error->IsProxy()) {
        auto object = error.As<v8::Object>();
        event.exception_name = error_data_string(isolate, context, object,
            v8::String::NewFromUtf8Literal(isolate, "name"));
        event.exception_message = error_data_string(isolate, context, object,
            v8::String::NewFromUtf8Literal(isolate, "message"));
        stack = v8::Exception::GetStackTrace(error);
    } else if (event.value_type == "DOMException") {
        // The native DOMException backing stores immutable name and message.
        auto* host = host_object_backing(error);
        event.exception_name = property_text(isolate, host->get_property(isolate, context, "name"));
        event.exception_message = property_text(isolate, host->get_property(isolate, context, "message"));
    }

    std::string resource;
    int line = 0;
    int column = -1;
    if (!message.IsEmpty()) {
        resource = property_text(isolate, message->GetScriptResourceName());
        if (!context.IsEmpty()) {
            line = message->GetLineNumber(context).FromMaybe(0);
            column = message->GetStartColumn(context).FromMaybe(-1);
        }
        if (stack.IsEmpty()) stack = message->GetStackTrace();
    }
    if (auto* trace = access_trace_from_isolate(isolate)) {
        trace->capture_async_source(event, stack, message);
    }
    if (!stack.IsEmpty() && stack->GetFrameCount() > 0) {
        event.exception_stack = render_stack(isolate, stack);
        if (resource.empty()) {
            auto frame = stack->GetFrame(isolate, 0);
            resource = property_text(isolate, frame->GetScriptNameOrSourceURL());
            line = frame->GetLineNumber();
            column = frame->GetColumn() - 1;
        }
    }
    // Keep the initiating API's resource even if a callback in another
    // script rejected it. The exception location identifies the failure.
    if (!resource.empty()) {
        if (!event.origin_seq) event.resource_name = resource;
        event.exception_location = resource;
        if (line > 0) {
            event.exception_location += ":" + std::to_string(line);
            if (column >= 0) event.exception_location += ":" + std::to_string(column);
        }
    }
}

void* returned_structure_handler_token() noexcept {
    alignas(void*) static char token = 0;
    return &token;
}

bool is_traced_returned_structure_proxy(v8::Local<v8::Value> value) noexcept {
    try {
        if (value.IsEmpty() || !value->IsProxy()) return false;
        v8::Local<v8::Value> handler = value.As<v8::Proxy>()->GetHandler();
        if (handler.IsEmpty() || !handler->IsObject() || handler->IsProxy()) {
            return false;
        }
        v8::Local<v8::Object> handler_obj = handler.As<v8::Object>();
        return handler_obj->InternalFieldCount() == 3 &&
               handler_obj->GetAlignedPointerFromInternalField(
                   0, v8::kEmbedderDataTypeTagDefault) ==
                   returned_structure_handler_token();
    } catch (...) {
        return false;
    }
}

v8::Local<v8::Value> unwrap_traced_returned_structure(
    v8::Local<v8::Value> value) noexcept {
    try {
        for (int depth = 0;
             depth < 32 && is_traced_returned_structure_proxy(value);
             ++depth) {
            value = value.As<v8::Proxy>()->GetTarget();
        }
    } catch (...) {
        // Diagnostic unwrapping must never alter script outcomes.
    }
    return value;
}

std::string access_value_summary(v8::Isolate* isolate,
                                 v8::Local<v8::Value> value) {
    value = unwrap_traced_returned_structure(value);
    if (value.IsEmpty() || value->IsUndefined()) {
        return "undefined";
    }
    if (value->IsNull()) {
        return "null";
    }
    if (value->IsBoolean()) {
        return value->BooleanValue(isolate) ? "boolean:true" : "boolean:false";
    }
    if (value->IsNumber()) {
        char buffer[40];
        std::snprintf(buffer, sizeof(buffer), "%.17g",
                      value.As<v8::Number>()->Value());
        return std::string("number:") + buffer;
    }
    if (value->IsString()) {
        return summarize_string(isolate, value.As<v8::String>());
    }
    if (value->IsBigInt()) {
        return "bigint";
    }
    if (value->IsSymbol()) {
        return "symbol";
    }
    if (value->IsFunction()) {
        return "function";
    }
    if (value->IsArray()) {
        return "array";
    }
    if (value->IsObject()) {
        return host_object_backing(value) != nullptr ? "host_object" : "object";
    }
    return "unknown";
}

std::string access_host_type(v8::Local<v8::Value> value) noexcept {
    try {
        if (value.IsEmpty() || !value->IsObject() || value->IsProxy()) return {};
        auto* host = host_object_backing(value);
        return host != nullptr ? host->prototype_key() : std::string();
    } catch (...) {
        return {};  // Optional diagnostics must not replace script behavior.
    }
}

std::vector<std::string> access_argument_types(
    const v8::FunctionCallbackInfo<v8::Value>& info) noexcept {
    try {
        std::vector<std::string> types;
        for (int index = 0; index < info.Length(); ++index) {
            auto type = access_host_type(info[index]);
            if (type.empty()) continue;
            if (types.empty()) types.resize(static_cast<std::size_t>(info.Length()));
            types[static_cast<std::size_t>(index)] = std::move(type);
        }
        return types;
    } catch (...) {
        return {};
    }
}

std::vector<std::string> access_argument_summaries(
    v8::Isolate* isolate, const v8::FunctionCallbackInfo<v8::Value>& info) {
    const int count = info.Length();
    std::vector<std::string> summaries;
    summaries.reserve(static_cast<std::size_t>(count));
    std::size_t bytes = 0;
    for (int i = 0; i < count; ++i) {
        summaries.push_back(access_value_summary(isolate, info[i]));
        bytes += AccessTrace::summary_bytes(summaries.back());
        if (bytes > AccessTrace::kPayloadLimit) {
            return {AccessTrace::kOversizeSummary};
        }
    }
    return summaries;
}

void access_capture_exception(v8::Isolate* isolate,
                              v8::Local<v8::Context> context,
                              v8::TryCatch& try_catch,
                              AccessCompletion& completion) {
    completion.outcome = "threw";
    v8::Local<v8::Message> message = try_catch.Message();
    if (!message.IsEmpty()) {
        completion.exception_message = property_text(isolate, message->Get());
        v8::Local<v8::Value> resource = message->GetScriptResourceName();
        const std::string resource_name = property_text(isolate, resource);
        int line = 0;
        int column = 0;
        bool has_line = false;
        bool has_column = false;
        if (!context.IsEmpty()) {
            has_line = message->GetLineNumber(context).To(&line);
            has_column = message->GetStartColumn(context).To(&column);
        }
        if (!resource_name.empty()) {
            completion.exception_location = resource_name;
        }
        if (has_line) {
            if (!completion.exception_location.empty()) {
                completion.exception_location += ":";
            }
            completion.exception_location += std::to_string(line);
        }
        if (has_column) {
            completion.exception_location += ":";
            completion.exception_location += std::to_string(column);
        }
        v8::Local<v8::StackTrace> stack = message->GetStackTrace();
        completion.exception_stack = render_stack(isolate, stack);
    }
    v8::Local<v8::Value> exception = try_catch.Exception();
    if (!exception.IsEmpty() && exception->IsObject()) {
        v8::Local<v8::String> constructor =
            exception.As<v8::Object>()->GetConstructorName();
        if (!constructor.IsEmpty()) {
            completion.exception_name = copy_string(isolate, constructor, 128);
        }
    }
    if (completion.exception_stack.empty()) {
        completion.exception_stack = render_stack(
            isolate, v8::StackTrace::CurrentStackTrace(
                         isolate, 20, v8::StackTrace::kDetailed));
    }
}

AccessCallCompletion::AccessCallCompletion(
    v8::Isolate* isolate, std::uint64_t seq,
    const v8::FunctionCallbackInfo<v8::Value>& info)
    : isolate_(isolate), seq_(seq), info_(&info),
      runtime_origin_(access_trace_from_isolate(isolate), isolate, AccessOriginKind::kRuntime) {
    if (seq_ == 0) {
        return;
    }
    try {
        try_catch_.emplace(isolate);
        completion_.argument_count = static_cast<std::uint64_t>(info.Length());
        completion_.argument_summaries =
            access_argument_summaries(isolate, info);
        completion_.argument_types = access_argument_types(info);
    } catch (...) {
        try_catch_.reset();
    }
}

AccessCallCompletion::~AccessCallCompletion() noexcept {
    if (seq_ == 0) {
        return;
    }
    AccessTrace* trace = access_trace_from_isolate(isolate_);
    bool caught = false;
    try {
        caught = try_catch_ && try_catch_->HasCaught();
        if (caught) {
            completion_.outcome = "threw";
            access_capture_exception(isolate_, isolate_->GetCurrentContext(),
                                     *try_catch_, completion_);
        } else {
            completion_.outcome = "returned";
            auto returned = info_->GetReturnValue().Get();
            // A constructor's primitive/implicit return yields the allocated
            // receiver, while an explicit object replaces it (normal JS rules).
            if (info_->IsConstructCall() && !returned->IsObject()) returned = info_->This();
            completion_.return_summary = access_value_summary(isolate_, returned);
            completion_.return_type = access_host_type(returned);
        }
        if (trace != nullptr) {
            trace->complete(seq_, std::move(completion_),
                            caught ? v8::Local<v8::Value>() : info_->GetReturnValue().Get());
        }
    } catch (...) {
        // Metadata is best-effort; never alter the callback's behavior.
    }
    if (caught && try_catch_) {
        try {
            (void)try_catch_->ReThrow();
        } catch (...) {
            // ReThrow itself does not throw; keep the destructor noexcept.
        }
    }
}

AccessPropertyCompletion::AccessPropertyCompletion(
    v8::Isolate* isolate, std::uint64_t seq,
    const v8::PropertyCallbackInfo<v8::Value>& info)
    : isolate_(isolate), seq_(seq), info_(&info),
      runtime_origin_(access_trace_from_isolate(isolate), isolate, AccessOriginKind::kRuntime) {
    if (seq_ == 0) {
        return;
    }
    try {
        try_catch_.emplace(isolate);
    } catch (...) {
        try_catch_.reset();
    }
}

AccessPropertyCompletion::~AccessPropertyCompletion() noexcept {
    if (seq_ == 0) {
        return;
    }
    AccessTrace* trace = access_trace_from_isolate(isolate_);
    bool caught = false;
    try {
        caught = try_catch_ && try_catch_->HasCaught();
        if (caught) {
            completion_.outcome = "threw";
            access_capture_exception(isolate_, isolate_->GetCurrentContext(),
                                     *try_catch_, completion_);
        } else {
            completion_.outcome = "returned";
            completion_.value_summary = access_value_summary(
                isolate_, info_->GetReturnValue().Get());
            completion_.value_type = access_host_type(info_->GetReturnValue().Get());
        }
        if (trace != nullptr) {
            trace->complete(seq_, std::move(completion_),
                            caught ? v8::Local<v8::Value>() : info_->GetReturnValue().Get());
        }
    } catch (...) {
        // Metadata is best-effort; never alter the callback's behavior.
    }
    if (caught && try_catch_) {
        try {
            (void)try_catch_->ReThrow();
        } catch (...) {
            // ReThrow itself does not throw; keep the destructor noexcept.
        }
    }
}

AccessPropertySetCompletion::AccessPropertySetCompletion(
    v8::Isolate* isolate, std::uint64_t seq,
    const v8::PropertyCallbackInfo<void>& /*info*/,
    v8::Local<v8::Value> value)
    : AccessPropertySetCompletion(isolate, seq, value) {}

AccessPropertySetCompletion::AccessPropertySetCompletion(v8::Isolate* isolate,
    std::uint64_t seq, const v8::PropertyCallbackInfo<v8::Boolean>&,
    v8::Local<v8::Value> value)
    : AccessPropertySetCompletion(isolate, seq, value) {}

AccessPropertySetCompletion::AccessPropertySetCompletion(v8::Isolate* isolate,
    std::uint64_t seq, v8::Local<v8::Value> value)
    : isolate_(isolate), seq_(seq),
      runtime_origin_(access_trace_from_isolate(isolate), isolate, AccessOriginKind::kRuntime) {
    if (seq_ == 0) {
        return;
    }
    try {
        try_catch_.emplace(isolate);
        completion_.value_summary = access_value_summary(isolate, value);
        completion_.value_type = access_host_type(value);
    } catch (...) {
        try_catch_.reset();
    }
}

AccessPropertySetCompletion::~AccessPropertySetCompletion() noexcept {
    if (seq_ == 0) {
        return;
    }
    AccessTrace* trace = access_trace_from_isolate(isolate_);
    bool caught = false;
    try {
        caught = try_catch_ && try_catch_->HasCaught();
        if (caught) {
            completion_.outcome = "threw";
            access_capture_exception(isolate_, isolate_->GetCurrentContext(),
                                     *try_catch_, completion_);
        } else {
            completion_.outcome = "returned";
        }
        if (trace != nullptr) {
            trace->complete(seq_, std::move(completion_));
        }
    } catch (...) {
        // Metadata is best-effort; never alter the callback's behavior.
    }
    if (caught && try_catch_) {
        try {
            (void)try_catch_->ReThrow();
        } catch (...) {
            // ReThrow itself does not throw; keep the destructor noexcept.
        }
    }
}

AccessFunctionPropertyCompletion::AccessFunctionPropertyCompletion(
    v8::Isolate* isolate, std::uint64_t seq,
    const v8::FunctionCallbackInfo<v8::Value>& info, AccessOperation operation)
    : isolate_(isolate), seq_(seq), info_(&info), operation_(operation),
      runtime_origin_(access_trace_from_isolate(isolate), isolate, AccessOriginKind::kRuntime) {
    if (seq_ == 0) return;
    try {
        try_catch_.emplace(isolate);
        if (operation_ == AccessOperation::kSet) {
            completion_.value_summary = access_value_summary(isolate,
                info.Length() > 0 ? info[0] : v8::Local<v8::Value>(v8::Undefined(isolate)));
            if (info.Length() > 0) completion_.value_type = access_host_type(info[0]);
        }
    } catch (...) {
        try_catch_.reset();
    }
}

AccessFunctionPropertyCompletion::~AccessFunctionPropertyCompletion() noexcept {
    if (seq_ == 0) return;
    bool caught = false;
    try {
        caught = try_catch_ && try_catch_->HasCaught();
        if (caught) {
            completion_.outcome = "threw";
            access_capture_exception(isolate_, isolate_->GetCurrentContext(), *try_catch_, completion_);
        } else {
            completion_.outcome = "returned";
            if (operation_ == AccessOperation::kGet) {
                completion_.value_summary = access_value_summary(isolate_, info_->GetReturnValue().Get());
                completion_.value_type = access_host_type(info_->GetReturnValue().Get());
            }
        }
        if (auto* trace = access_trace_from_isolate(isolate_)) {
            trace->complete(seq_, std::move(completion_),
                            caught ? v8::Local<v8::Value>() : info_->GetReturnValue().Get());
        }
    } catch (...) {
        // Recording must never alter the observed property operation.
    }
    if (caught && try_catch_) {
        try { (void)try_catch_->ReThrow(); } catch (...) {}
    }
}

}  // namespace iv8
