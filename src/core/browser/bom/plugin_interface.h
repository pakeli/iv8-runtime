#pragma once

#include "iv8/v8_headers.h"

namespace iv8 { class PageState; }

namespace iv8::browser {

struct PluginCollections {
    v8::Local<v8::Object> plugins;
    v8::Local<v8::Object> mime_types;
};

bool install_plugin_interface(v8::Isolate* isolate,
                              v8::Local<v8::Context> context);
PluginCollections create_plugin_collections(v8::Isolate* isolate,
    v8::Local<v8::Context> context, PageState* owner, bool pdf_enabled);

}  // namespace iv8::browser
