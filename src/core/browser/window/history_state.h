#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "iv8/v8_headers.h"

namespace iv8::browser {

// A record returns undefined to request a property walk. V8 snapshots native
// leaves in their original format and rejects unsupported objects immediately.
v8::MaybeLocal<v8::Value> prepare_history_leaf(v8::Isolate* isolate,
    v8::Local<v8::Context> context, v8::Local<v8::Value> value,
    const std::string& operation, v8::Local<v8::ArrayBuffer> copied_buffer);

bool serialize_history_state(v8::Isolate* isolate, v8::Local<v8::Context> context,
    v8::Local<v8::Value> value, const std::string& operation,
    std::vector<std::uint8_t>* output);

}  // namespace iv8::browser
