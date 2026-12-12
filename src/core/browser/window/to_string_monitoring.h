#pragma once

#include "iv8/v8_headers.h"

namespace iv8::browser {

// Observe calls while delegating raw receivers to the original V8 intrinsics.
// Install only for debug, once before user scripts in each generation. Prod
// retains V8's original builtins; cached debug aliases share the same boundary.
bool install_to_string_monitoring(v8::Isolate* isolate,
    v8::Local<v8::Context> context,
                                  v8::FunctionCallback has_own_apply);

}  // namespace iv8::browser
