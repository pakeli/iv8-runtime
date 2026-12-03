#pragma once

#include "performance.h"

namespace iv8::browser {

bool install_performance_observer_interfaces(v8::Isolate* isolate,
    v8::Local<v8::Context> context, PageState* owner, PerformanceStore* store);

v8::Local<v8::Value> construct_performance_observer(v8::Isolate* isolate,
    v8::Local<v8::Context> context, PageState* owner, PerformanceStore* store,
    v8::Local<v8::Array> arguments);

void notify_performance_observers(v8::Isolate* isolate,
    v8::Local<v8::Context> context, PerformanceStore* store,
    const PerformanceEntryRecord& entry);

}  // namespace iv8::browser
