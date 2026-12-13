#include "iv8/page_state.h"

#include <memory>
#include <string>
#include <utility>

#include "iv8/browser_compatibility.h"
#include "iv8/js_exception.h"
#include "iv8/web_interface.h"
#include "iv8/web_method.h"

#include "internal/common.h"
#include "host/event_target.h"
#include "host/event_handler_names.h"
#include "host/node_hosts.h"
#include "host/document_host.h"
#include "bom/navigator_identity.h"
#include "bom/navigator_capabilities.h"
#include "bom/navigator_methods.h"
#include "bom/navigator_permissions_bom.h"
#include "bom/navigator_devices_bom.h"
#include "bom/navigator_remaining_bom.h"
#include "bom/legacy_quota.h"
#include "window/window_functions.h"
#include "window/window_presence_functions.h"
#include "window/window_shell_objects.h"
#include "window/window_error_support.h"
#include "window/window_trace_support.h"
#include "window/history.h"
#include "window/window_event_handlers.h"
#include "window/window_named_properties.h"
#include "window/post_message.h"
#include "web/blob_file_reader.h"
#include "window/window_metadata.h"
#include "dom/dom_node.h"
#include "internal/trace_hooks.h"
#include "web/base64_globals.h"
#include "web/crypto.h"
#include "web/file_system.h"
#include "web/encoding.h"
#include "bom/console.h"
#include "bom/web_storage.h"
#include "bom/navigator_parts.h"
#include "bom/plugin_interface.h"
#include "bom/media_query.h"
#include "bom/visual_viewport.h"
#include "web/performance.h"
#include "web/performance_observer.h"
#include "web/structured_clone.h"
#include "web/dom_parser.h"
#include "host/attribute_hosts.h"
#include "web/capabilities.h"
#include "web/xml_http_request.h"
#include "web/event_constructors.h"
#include "web/observable.h"
#include "web/scheduler.h"
#include "web/url.h"
#include "bootstrap/bootstrap_scripts.h"
#include "internal/event_support.h"

namespace iv8 {
using namespace browser;

namespace {

bool run_bootstrap(v8::Isolate* isolate, v8::Local<v8::Context> context,
                   AccessTrace& trace, const char* code, v8::Local<v8::Value>& result) {
    if (!install_script_call_trace_hooks(isolate, context)) return false;
    {
        pybind11::gil_scoped_release release;
        v8::Local<v8::String> source;
        v8::Local<v8::Script> script;
        if (!v8::String::NewFromUtf8(isolate, code).ToLocal(&source) ||
            !v8::Script::Compile(context, source).ToLocal(&script)) return false;
        trace.register_runtime_script(script->GetUnboundScript()->ScriptId());
        if (!script->Run(context).ToLocal(&result)) return false;
    }
    return clear_script_call_trace_hooks(isolate, context);
}

}  // namespace

// Stack-only view of one fresh generation. Installation order is observable
// through inherited properties and global key order. No handles escape here.
struct PageState::Installation {
    PageState& page;
    v8::Isolate* isolate;
    v8::Local<v8::Context> context;
    const std::string& base_url;
    v8::Local<v8::Object> global = context->Global();
    DocumentHost* document = static_cast<DocumentHost*>(page.document_host_);
    const bool secure = is_secure_context_url(base_url);

    bool interfaces();
    bool host_objects();
    bool window_methods();
    bool window_metadata();
    bool media();
    bool storage();
    bool events();
    bool messaging();
    bool encoding_and_urls();
    bool files_and_observers();
    bool compatibility();
};

void PageState::install_environment(v8::Isolate* isolate, v8::Local<v8::Context> context,
                                    const std::string& base_url) {
    Installation setup{*this, isolate, context, base_url};
    v8::TryCatch caught(isolate);
    const auto require = [&](const char* stage, bool installed) {
        if (caught.HasCaught()) {
            pybind11::gil_scoped_release release;
            throw JsEvalError(extract_js_error(isolate, context, caught, "<page-setup>"));
        }
        if (!installed) {
            throw PageSetupError(std::string("Page installation failed during ") + stage);
        }
    };
    require("interfaces", setup.interfaces());
    require("host objects", setup.host_objects());
    require("window methods", setup.window_methods());
    require("window metadata", setup.window_metadata());
    require("media", setup.media());
    require("storage", setup.storage());
    require("events", setup.events());
    require("messaging", setup.messaging());
    require("encoding and urls", setup.encoding_and_urls());
    require("files and observers", setup.files_and_observers());
    require("compatibility", setup.compatibility());
    require("diagnostics", restore_diagnostics(isolate, context));
}

bool PageState::Installation::interfaces() {
    page.access_trace_.bind_isolate(isolate);
    if (!capture_window_intrinsic_names(isolate, context)) return false;
    if (!install_native_api_trace_store(isolate, context, page.host_objects_)) return false;
    if (!install_web_interfaces(isolate, context, &web_interface_factory,
        v8::External::New(isolate, &page, v8::kExternalPointerTypeTagDefault))) return false;
    if (!install_plugin_interface(isolate, context)) return false;
    if (!install_xml_http_request_interfaces(isolate, context, secure)) return false;
    if (!install_navigator_identity_interfaces(isolate, context, &page.environment_)) return false;
    if (!install_navigator_capability_interfaces(isolate, context) ||
        !install_bom_event_interfaces(isolate, context, &page.environment_)) return false;
    if (!install_legacy_quota_interfaces(isolate, context, &page)) return false;
    if (!install_navigator_method_interfaces(isolate, context, &page, secure)) return false;
    if (!install_navigator_bom05_interfaces(isolate, context, &page, secure, base_url)) return false;
    if (!install_navigator_bom06_interfaces(isolate, context, &page, secure)) return false;
    if (!install_navigator_bom07_interfaces(isolate, context, &page, secure)) return false;
    if (!install_observable_and_abort_interfaces(isolate, context, &page)) return false;
    if (!install_file_system_interfaces(isolate, context, &page, secure)) return false;
    if (!install_dom_parser_interface(isolate, context, &page)) return false;
    if (!install_attribute_interfaces(isolate, context)) return false;
    if (!set_window_host(isolate, context, page.window_events_.get())) return false;
    if (!install_host_interface(isolate, context, page.window_events_.get())) return false;
    return true;
}

bool PageState::Installation::host_objects() {
    for (const auto& host : page.host_objects_) {
        const auto host_name = host->global_name();
        if (host_name.empty()) continue;
        if (host_name == "history") {
            if (!static_cast<HistoryHost*>(host.get())->install(isolate, context)) return false;
        } else if (host_name == "navigator" || host_name == "document" ||
                   host_name == "screen" || host_name == "console") {
            v8::Local<v8::String> property;
            if (!v8::String::NewFromUtf8(isolate, host_name.c_str()).ToLocal(&property)) return false;
            v8::PropertyAttribute attributes = v8::None;
            const auto own = global->HasOwnProperty(context, property);
            if (own.IsNothing()) return false;
            if (own.FromMaybe(false)) {
                const auto existing = global->GetPropertyAttributes(context, property);
                if (existing.IsNothing()) return false;
                attributes = existing.FromMaybe(v8::None);
            }
            v8::Local<v8::Object> object;
            if (!make_initial_host_object(isolate, context, host.get()).ToLocal(&object)) return false;
            if (host_name == "console" &&
                !install_console_extras(isolate, context, object,
                    static_cast<ConsoleHost*>(host.get()))) return false;
            if (!install_traced_window_data_property(isolate, context, global,
                    host_name, object, attributes)) return false;
        } else {
            if (!install_host_object(isolate, context, host.get())) return false;
        }
    }
    v8::Local<v8::Value> document_object;
    if (!global->Get(context, v8_string(isolate, "document")).ToLocal(&document_object) ||
        !document_object->IsObject()) return false;
    document->set_wrapper(isolate, document_object.As<v8::Object>());
    // Register tag-specific member sets without creating JS instances.
    for (const char* tag : {"html", "head", "body", "title", "div", "span", "p",
            "form", "script", "meta", "a", "area", "input", "button", "select",
            "textarea", "option", "canvas", "img", "iframe", "link", "style"}) {
        DomNode node;
        node.tag = tag;
        ElementHost host(&node, document);
        if (!install_host_interface(isolate, context, &host)) return false;
    }
    for (auto kind : {NodeKind::Text, NodeKind::Comment, NodeKind::DocumentFragment}) {
        DomNode node;
        node.kind = kind;
        if (kind == NodeKind::DocumentFragment) {
            DocumentFragmentHost host(&node, document);
            if (!install_host_interface(isolate, context, &host)) return false;
        } else {
            CharacterDataHost host(&node, document);
            if (!install_host_interface(isolate, context, &host)) return false;
        }
    }
    auto window_prototype = web_interface_prototype(isolate, context, "Window");
    if (!install_window_named_properties(isolate, context, document)) return false;
    if (window_prototype.IsEmpty() ||
        !global->SetPrototype(context, window_prototype).FromMaybe(false)) return false;
    v8::Local<v8::Value> location;
    if (!global->Get(context, v8_string(isolate, "location")).ToLocal(&location)) return false;
    if (!global->SetPrivate(context, window_location_slot(isolate), location).FromMaybe(false)) return false;
    v8::Local<v8::Function> location_getter;
    v8::Local<v8::Function> location_setter;
    if (!make_web_method(isolate, context, "get location", 0, &window_location_get).ToLocal(&location_getter) ||
        !make_web_method(isolate, context, "set location", 1, &window_location_set).ToLocal(&location_setter)) return false;
    v8::PropertyDescriptor location_descriptor(location_getter, location_setter);
    location_descriptor.set_enumerable(true);
    location_descriptor.set_configurable(false);
    if (!global->DefineProperty(context, v8_string(isolate, "location").As<v8::String>(), location_descriptor).FromMaybe(false)) return false;
    return true;
}

bool PageState::Installation::window_methods() {
    if (!install_global_function(isolate, context, global, "fetch", &offline_fetch)) return false;

    if (!global->Set(
        context, v8::String::NewFromUtf8Literal(isolate, "window"), global).FromMaybe(false)) return false;
    if (!global->Set(
        context, v8::String::NewFromUtf8Literal(isolate, "self"), global).FromMaybe(false)) return false;
    // M11-35: mutable window.name, persisted by PageState across load().
    if (!global->SetNativeDataProperty(
        context, v8::String::NewFromUtf8Literal(isolate, "name"),
        &window_name_getter, &window_name_setter,
        v8::External::New(isolate, &page, kWindowNameTag)).FromMaybe(false)) return false;
    // M11-50: writable window.status, reset per generation (see
    // install_page). It follows the same ToString + trace shape as name.
    if (!global->SetNativeDataProperty(
        context, v8::String::NewFromUtf8Literal(isolate, "status"),
        &window_status_getter, &window_status_setter,
        v8::External::New(isolate, &page, kWindowNameTag)).FromMaybe(false)) return false;
    // Preserve global key order and use the shared native method factory.
    static constexpr std::pair<const char*, v8::FunctionCallback> methods[] = {
        {"setTimeout", &set_timeout_callback},
        {"clearTimeout", &clear_timer_callback},
        {"setInterval", &set_interval_callback},
        {"clearInterval", &clear_timer_callback},
        {"queueMicrotask", &queue_microtask_callback},
        {"requestAnimationFrame", &request_animation_frame_callback},
        {"cancelAnimationFrame", &cancel_animation_frame_callback},
        {"requestIdleCallback", &request_idle_callback_callback},
        {"cancelIdleCallback", &cancel_idle_callback_callback},
        {"alert", &alert_callback},
        {"confirm", &confirm_callback},
        {"prompt", &prompt_callback},
        {"print", &print_callback},
        {"scroll", &window_scroll_callback},
        {"scrollTo", &window_scroll_to_callback},
        {"scrollBy", &window_scroll_by_callback},
        {"focus", &window_focus_callback},
        {"blur", &window_blur_callback},
        {"moveBy", &window_move_by_callback},
        {"moveTo", &window_move_to_callback},
        {"resizeBy", &window_resize_by_callback},
        {"resizeTo", &window_resize_to_callback},
        {"stop", &window_stop_callback},
        {"structuredClone", &structured_clone_callback},
    };
    for (const auto& [name, callback] : methods) {
        if (!install_global_function(isolate, context, global, name, callback)) return false;
    }
    if (!install_performance_interfaces(
            isolate, context, &page, page.performance_store_.get(), base_url)) return false;
    // BOM-10 digest slice: native Crypto/SubtleCrypto with browser
    // secure-context gating, while random APIs keep OS entropy.
    if (!install_crypto_interfaces(isolate, context, &page, secure)) return false;
    return true;
}

bool PageState::Installation::window_metadata() {
    // Read-only geometry and capability accessors use the Page configuration.
    // Keep their registration order stable across generations.
    {
        // Host-access trace step 5: these were read-only data properties;
        // they are now read-only native accessors so their reads can be
        // observed. Values and assignment behavior are unchanged.
        const auto define_traced_readonly = [&](const char* name) {
            v8::Local<v8::String> key;
            if (!v8::String::NewFromUtf8(isolate, name).ToLocal(&key)) return false;
            return global->SetNativeDataProperty(
                context, key,
                &window_metadata_getter, nullptr,
                v8::External::New(isolate, &page, kWindowTraceTag),
                static_cast<v8::PropertyAttribute>(
                    v8::ReadOnly | v8::DontDelete)).FromMaybe(false);
        };
        for (const char* name : {
                 "devicePixelRatio", "innerWidth", "innerHeight", "outerWidth", "outerHeight",
                 "screenX", "screenY", "length", "screenLeft", "screenTop",
                 "isSecureContext", "origin", "crossOriginIsolated", "closed"}) {
            if (!define_traced_readonly(name)) return false;
        }
        // Chrome exposes frameElement as an ordinary configurable
        // accessor. Keeping DontDelete here incorrectly prevents a
        // script from installing its own accessor on the Window.
        v8::Local<v8::Function> frame_element_getter;
        if (!make_web_method(isolate, context, "get frameElement", 0,
                &window_frame_element_getter).ToLocal(&frame_element_getter)) return false;
        v8::PropertyDescriptor frame_element_descriptor(
            frame_element_getter, v8::Undefined(isolate));
        frame_element_descriptor.set_enumerable(true);
        frame_element_descriptor.set_configurable(true);
        if (!global->DefineProperty(context,
                v8::String::NewFromUtf8Literal(isolate, "frameElement"),
                frame_element_descriptor).FromMaybe(false)) return false;
        // M11-50: no layout engine, so the viewport never scrolls.
        // scrollX/scrollY are always 0 and the legacy pageXOffset /
        // pageYOffset names alias them; scroll()/scrollTo()/scrollBy()
        // are no-ops (installed above with the other global stubs).
        if (!define_traced_readonly("scrollX")) return false;
        if (!define_traced_readonly("scrollY")) return false;
        if (!define_traced_readonly("pageXOffset")) return false;
        if (!define_traced_readonly("pageYOffset")) return false;
        // M11-39: this runtime has exactly one top-level browsing
        // context. parent/top/frames alias the window itself; there is
        // no opener and no child frame collection. parent and frames are
        // replaceable; top is the [LegacyUnforgeable] read-only alias.
        // Step 5i: these are traced accessors now. parent/frames/opener
        // keep their writable+configurable behavior (the setter stores a
        // per-generation replacement, and `delete` / top-level `let`
        // declarations still work); top stays read-only. Descriptor reads
        // evaluate the getter.
        const auto define_traced_alias = [&](const char* name,
                                             bool writable) {
            v8::Local<v8::String> key;
            if (!v8::String::NewFromUtf8(isolate, name).ToLocal(&key)) return false;
            v8::Local<v8::Value> data =
                v8::External::New(isolate, &page, kWindowAliasTag);
            if (writable) {
                return global->SetNativeDataProperty(
                    context, key, &window_alias_getter,
                    &window_alias_setter, data,
                    v8::PropertyAttribute::None).FromMaybe(false);
            } else {
                return global->SetNativeDataProperty(
                    context, key, &window_alias_getter, nullptr, data,
                    static_cast<v8::PropertyAttribute>(
                        v8::ReadOnly | v8::DontDelete)).FromMaybe(false);
            }
        };
        if (!define_traced_alias("parent", true)) return false;
        if (!define_traced_alias("top", false)) return false;
        if (!define_traced_alias("frames", true)) return false;
        if (!define_traced_alias("opener", true)) return false;
        // M11-50: browser-chrome BarProp metadata. There is no browser
        // UI, but the reported desktop window is complete: every bar is
        // a fresh read-only {visible: true} object. These are plain
        // metadata with independent per-object trace identities.
        const auto define_bar_prop = [&](const char* name) {
            v8::Local<v8::Object> bar = v8::Object::New(isolate);
            if (!install_traced_api_data_property(isolate, context, bar,
                "visible", v8::True(isolate), native_api_identity(isolate, bar), "window", name,
                static_cast<v8::PropertyAttribute>(v8::ReadOnly |
                                                   v8::DontDelete))) return false;
            return install_traced_window_data_property(isolate, context, global, name, bar,
                static_cast<v8::PropertyAttribute>(v8::ReadOnly |
                                                   v8::DontDelete));
        };
        if (!define_bar_prop("locationbar") || !define_bar_prop("menubar") ||
            !define_bar_prop("personalbar") || !define_bar_prop("scrollbars") ||
            !define_bar_prop("statusbar") || !define_bar_prop("toolbar")) return false;
        // M11-50: legacy alias required by older feature detection.
        v8::Local<v8::Value> navigator_value;
        if (!global->Get(context, v8_string(isolate, "navigator"))
                .ToLocal(&navigator_value)) return false;
        if (!install_traced_window_data_property(isolate, context, global,
                "clientInformation", navigator_value,
                static_cast<v8::PropertyAttribute>(v8::ReadOnly | v8::DontDelete))) return false;
    }
    return true;
}

bool PageState::Installation::media() {
    // Step 5g: temporary native factory the bootstrap captures in a
    // closure and deletes immediately, so matchMedia stays a JS function
    // while each result object gets a traceable HostObject backing.
    {
        v8::Local<v8::Function> factory;
        if (!v8::FunctionTemplate::New(
                isolate, &make_media_query_list_callback,
                v8::External::New(isolate, &page, kMediaQueryFactoryTag))
                ->GetFunction(context).ToLocal(&factory)) return false;
        if (!global->Set(
            context,
            v8::String::NewFromUtf8Literal(
                isolate, "__iv8MakeMediaQueryList"),
            factory).FromMaybe(false)) return false;
    }
    // M11-41..M11-45 BOM metadata/device stubs. Installed after the
    // window dimensions and navigator so the bootstrap can derive the
    // static visual viewport and media-query results from them.
    {
        v8::Local<v8::Value> match_media;
        if (!run_bootstrap(isolate, context, page.access_trace_, kBomExtrasBootstrap, match_media) ||
            !match_media->IsFunction() ||
            !install_traced_window_data_property(isolate, context, global,
                "matchMedia", match_media,
                static_cast<v8::PropertyAttribute>(v8::ReadOnly | v8::DontDelete))) return false;
    }
    // Never leave the temporary factory visible to page scripts.
    if (!global->Delete(
        context,
        v8::String::NewFromUtf8Literal(isolate,
                                       "__iv8MakeMediaQueryList")).FromMaybe(false)) return false;
    // Step 5d: the static visual viewport is a HostObject (the bootstrap
    // above no longer creates it), so get/set/call/probe entries are
    // observable. Width/height still come from page.environment_; the global
    // property stays read-only. Internal descriptor change: inner
    // metadata fields are now native accessors instead of data
    // properties; values and write behavior are unchanged.
    {
        auto viewport =
            std::make_unique<VisualViewportHost>(&page.environment_);
        v8::Local<v8::Object> viewport_object;
        if (!make_initial_host_object(isolate, context, viewport.get()).ToLocal(&viewport_object)) return false;
        page.host_objects_.push_back(std::move(viewport));
        if (!install_traced_window_data_property(isolate, context, global,
            "visualViewport", viewport_object,
            static_cast<v8::PropertyAttribute>(v8::ReadOnly |
                                               v8::DontDelete))) return false;
    }
    return true;
}

bool PageState::Installation::storage() {
    // M11-7 Web Storage: two independent, per-Page in-memory stores.
    // The backings live in PageState (so they survive load()); each
    // generation installs fresh branded Storage instances over them.
    // Shared prototype members resolve the actual receiver's store.
    {
        const auto install_storage = [&](const char* name,
                                         StorageStore* store) -> bool {
            v8::Local<v8::Object> storage;
            if (!make_storage_object(isolate, context, store).ToLocal(&storage)) return false;
            auto prototype = web_interface_prototype(isolate, context, "Storage");
            if (prototype.IsEmpty() || !storage->SetPrototype(context, prototype).FromMaybe(false)) return false;
            const auto add_method = [&](const char* method,
                                        v8::FunctionCallback callback) {
                const auto exists = prototype->HasOwnProperty(context, v8_string(isolate, method).As<v8::String>());
                if (exists.IsNothing()) return false;
                if (exists.FromJust()) return true;
                v8::Local<v8::Function> fn;
                if (!make_web_method(isolate, context, method,
                        web_method_length("storage", method), callback)
                        .ToLocal(&fn)) return false;
                return install_traced_api_data_property(isolate, context, prototype,
                    method, fn, native_api_identity(isolate, prototype),
                    "host_object", "Storage.prototype");
            };
            if (!add_method("getItem", &storage_get_item)) return false;
            if (!add_method("setItem", &storage_set_item)) return false;
            if (!add_method("removeItem", &storage_remove_item)) return false;
            if (!add_method("clear", &storage_clear)) return false;
            if (!add_method("key", &storage_key)) return false;
            const auto has_length = prototype->HasOwnProperty(context, v8_string(isolate, "length").As<v8::String>());
            if (has_length.IsNothing()) return false;
            if (!has_length.FromJust()) {
                v8::Local<v8::Function> getter;
                if (!make_web_method(isolate, context, "get length", 0,
                        &storage_length_getter).ToLocal(&getter)) return false;
                v8::PropertyDescriptor descriptor(getter, v8::Undefined(isolate));
                descriptor.set_enumerable(true);
                descriptor.set_configurable(true);
                if (!prototype->DefineProperty(context, v8_string(isolate, "length").As<v8::String>(), descriptor).FromMaybe(false)) return false;
            }
            return install_traced_window_data_property(isolate, context, global,
                name, storage,
                static_cast<v8::PropertyAttribute>(v8::ReadOnly |
                                                   v8::DontDelete));
        };
        if (!install_storage("localStorage", &page.local_storage_) ||
            !install_storage("sessionStorage", &page.session_storage_)) return false;
    }
    return true;
}

bool PageState::Installation::events() {
    // M3-3 minimal Event constructor (global `Event`). document/element
    // expose addEventListener/removeEventListener/dispatchEvent via their
    // host-object methods; this is the event value they dispatch.
    v8::Local<v8::FunctionTemplate> event_template =
        v8::FunctionTemplate::New(isolate, &traced_event_constructor,
            v8::String::NewFromUtf8Literal(isolate, "Event"), {}, 1);
    // SetClassName requires a Local<String> (v8_string yields
    // Local<Value>), so build the name string directly.
    event_template->SetClassName(
        v8::String::NewFromUtf8Literal(isolate, "Event"));
    auto ui_event_template = v8::FunctionTemplate::New(
        isolate, &traced_event_constructor,
        v8::String::NewFromUtf8Literal(isolate, "UIEvent"), {}, 1);
    ui_event_template->SetClassName(v8::String::NewFromUtf8Literal(isolate, "UIEvent"));
    ui_event_template->Inherit(event_template);
    // Build both Event and UIEvent inheritance before instantiating
    // any template. Each subclass reuses
    // event_constructor for type / bubbles / target / currentTarget /
    // stopPropagation.
    auto make_event_subclass = [&](const char* name) {
        v8::Local<v8::String> interface_name_value;
        if (!v8::String::NewFromUtf8(isolate, name).ToLocal(&interface_name_value)) {
            return v8::Local<v8::FunctionTemplate>();
        }
        v8::Local<v8::FunctionTemplate> tpl =
            v8::FunctionTemplate::New(isolate, &traced_event_constructor,
                interface_name_value, {}, 1);
        tpl->SetClassName(interface_name_value);
        const std::string interface_name(name);
        tpl->Inherit(interface_name == "MouseEvent" || interface_name == "KeyboardEvent" ||
            interface_name == "FocusEvent" ? ui_event_template : event_template);
        return tpl;
    };
    const auto custom_event_template =
        make_event_subclass("CustomEvent");
    const auto mouse_event_template =
        make_event_subclass("MouseEvent");
    const auto keyboard_event_template = make_event_subclass("KeyboardEvent");
    const auto focus_event_template =
        make_event_subclass("FocusEvent");
    const auto message_event_template =
        make_event_subclass("MessageEvent");
    if (custom_event_template.IsEmpty() || mouse_event_template.IsEmpty() ||
        keyboard_event_template.IsEmpty() || focus_event_template.IsEmpty() ||
        message_event_template.IsEmpty()) return false;
    v8::Local<v8::Function> event_function;
    v8::Local<v8::Value> event_prototype;
    if (!event_template->GetFunction(context).ToLocal(&event_function) ||
        !event_function->Get(context, v8_string(isolate, "prototype")).ToLocal(&event_prototype) ||
        !event_prototype->IsObject() ||
        !global->Set(context, v8_string(isolate, "Event"), event_function).FromMaybe(false) ||
        !install_event_prototype_members(isolate, context, event_function,
            event_prototype.As<v8::Object>()) ||
        !register_existing_web_interface(isolate, context, "Event", event_function,
            event_prototype.As<v8::Object>())) return false;
    const auto install_event_subclass =
        [&](const char* name,
            v8::Local<v8::FunctionTemplate> tpl) {
            v8::Local<v8::Function> function;
            v8::Local<v8::Value> prototype;
            if (!tpl->GetFunction(context).ToLocal(&function) ||
                !function->Get(context, v8_string(isolate, "prototype")).ToLocal(&prototype) ||
                !prototype->IsObject()) return false;
            v8::Local<v8::Value> parent;
            const std::string interface_name(name);
            const bool ui_child = interface_name == "MouseEvent" ||
                interface_name == "KeyboardEvent" || interface_name == "FocusEvent";
            if (!global->Get(context, v8_string(isolate, ui_child ? "UIEvent" : "Event"))
                     .ToLocal(&parent) || !parent->IsObject() ||
                !function->SetPrototype(context, parent).FromMaybe(false) ||
                !global->Set(context, v8_string(isolate, name), function).FromMaybe(false) ||
                !register_existing_web_interface(isolate, context, name, function,
                    prototype.As<v8::Object>())) return false;
            return interface_name != "UIEvent" || install_ui_event_prototype_members(
                isolate, context, prototype.As<v8::Object>());
        };
    if (!install_event_subclass("UIEvent", ui_event_template) ||
        !install_event_subclass("CustomEvent", custom_event_template) ||
        !install_event_subclass("MouseEvent", mouse_event_template) ||
        !install_event_subclass("KeyboardEvent", keyboard_event_template) ||
        !install_event_subclass("FocusEvent", focus_event_template) ||
        !install_event_subclass("MessageEvent", message_event_template) ||
        !install_scheduler_interfaces(isolate, context, &page)) return false;
    return true;
}

bool PageState::Installation::messaging() {
    // Window uses the shared EventTarget methods. Event handlers and
    // postMessage delivery still carry the native listener backing.
    v8::Local<v8::External> window_data = v8::External::New(
        isolate, static_cast<EventTargetHost*>(page.window_events_.get()),
        kWindowEventsTag);
    auto event_target_prototype = web_interface_prototype(isolate, context, "EventTarget");
    for (const char* name : {"addEventListener", "removeEventListener", "dispatchEvent"}) {
        v8::Local<v8::Value> function;
        if (event_target_prototype.IsEmpty() || !event_target_prototype->Get(context, v8_string(isolate, name)).ToLocal(&function)) return false;
        if (!global->Set(context, v8_string(isolate, name), function).FromMaybe(false)) return false;
    }
    // M11-51: bounded Window event handler attributes. They share the
    // same WindowEventTarget backing as addEventListener, run after the
    // regular listeners at this target, and expose null when unset.
    for (const std::string& handler_name : event_handler_names(EventHandlerTarget::kWindow)) {
        auto binding = v8::Array::New(isolate, 2);
        if (!binding->CreateDataProperty(context, 0, window_data).FromMaybe(false) ||
            !binding->CreateDataProperty(context, 1, v8_string(isolate, handler_name)).FromMaybe(false)) return false;
        v8::Local<v8::Function> getter;
        v8::Local<v8::Function> setter;
        if (!make_web_method(isolate, context, "get " + handler_name, 0,
                &window_event_handler_function_getter, binding).ToLocal(&getter) ||
            !make_web_method(isolate, context, "set " + handler_name, 1,
                &window_event_handler_function_setter, binding).ToLocal(&setter)) return false;
        v8::PropertyDescriptor descriptor(getter, setter);
        descriptor.set_enumerable(true);
        descriptor.set_configurable(true);
        if (!global->DefineProperty(context, v8_string(isolate, handler_name).As<v8::String>(),
                descriptor).FromMaybe(false)) return false;
    }
    // M11-52: hidden natives used by the postMessage bootstrap. The
    // wrapper captures and removes them, so page scripts only see the
    // normal window.postMessage function.
    {
        v8::Local<v8::Function> dispatch_fn;
        if (!v8::FunctionTemplate::New(isolate,
                                      &window_post_message_dispatch,
                                      window_data)
                ->GetFunction(context).ToLocal(&dispatch_fn)) return false;
        if (!global->Set(
            context,
            v8::String::NewFromUtf8Literal(
                isolate, "__iv8PostMessageDispatch"),
            dispatch_fn).FromMaybe(false)) return false;
        v8::Local<v8::Value> result;
        if (!run_bootstrap(isolate, context, page.access_trace_,
                           kWindowPostMessageBootstrap, result)) return false;
        if (!global->Delete(
            context,
            v8::String::NewFromUtf8Literal(
                isolate, "__iv8PostMessageDispatch")).FromMaybe(false)) return false;
        if (!global->Delete(
            context,
            v8::String::NewFromUtf8Literal(
                isolate, "__iv8PostMessageRecord")).FromMaybe(false)) return false;
    }
    return true;
}

bool PageState::Installation::encoding_and_urls() {
    // M8-1 TextEncoder / TextDecoder (UTF-8 only): constructor functions with
    // a prototype method + a read-only `encoding` prototype data property.
    auto install_encoding_ctor =
        [&](const char* class_name, v8::FunctionCallback ctor,
            const char* method_name, v8::FunctionCallback method) {
            v8::Local<v8::FunctionTemplate> tpl =
                v8::FunctionTemplate::New(isolate, ctor);
            v8::Local<v8::String> name;
            if (!v8::String::NewFromUtf8(isolate, class_name).ToLocal(&name)) return false;
            tpl->SetClassName(name);
            v8::Local<v8::ObjectTemplate> proto = tpl->PrototypeTemplate();
            proto->Set(isolate, method_name,
                       v8::FunctionTemplate::New(isolate, method));
            proto->Set(isolate, "encoding",
                       v8::String::NewFromUtf8Literal(isolate, "utf-8"),
                       v8::ReadOnly);
            v8::Local<v8::Function> function;
            return tpl->GetFunction(context).ToLocal(&function) &&
                global->Set(context, name, function).FromMaybe(false);
        };
    if (!install_encoding_ctor("TextEncoder", &text_encoder_constructor,
                          "encode", &text_encoder_encode)) return false;
    if (!install_encoding_ctor("TextDecoder", &text_decoder_constructor,
                          "decode", &text_decoder_decode)) return false;

    // M8-2 global URL: constructor with read-only per-instance fields (set in
    // the constructor) + toString / toJSON prototype methods returning href.
    {
        v8::Local<v8::FunctionTemplate> url_tpl =
            v8::FunctionTemplate::New(isolate, &url_constructor);
        url_tpl->SetClassName(
            v8::String::NewFromUtf8Literal(isolate, "URL"));
        v8::Local<v8::ObjectTemplate> url_proto =
            url_tpl->PrototypeTemplate();
        url_proto->Set(isolate, "toString",
                       v8::FunctionTemplate::New(isolate, &url_to_href));
        url_proto->Set(isolate, "toJSON",
                       v8::FunctionTemplate::New(isolate, &url_to_json));
        v8::Local<v8::Function> function;
        if (!url_tpl->GetFunction(context).ToLocal(&function) ||
            !global->Set(context, v8_string(isolate, "URL"), function).FromMaybe(false)) return false;
    }

    // M8-3 global URLSearchParams: constructor + the seven query-parameter
    // methods on the prototype. Per-instance state lives in a private slot.
    {
        v8::Local<v8::FunctionTemplate> usp_tpl =
            v8::FunctionTemplate::New(isolate,
                                      &url_search_params_constructor);
        usp_tpl->SetClassName(
            v8::String::NewFromUtf8Literal(isolate, "URLSearchParams"));
        v8::Local<v8::ObjectTemplate> usp_proto =
            usp_tpl->PrototypeTemplate();
        const auto add_method = [&](const char* name,
                                    v8::FunctionCallback cb) {
            usp_proto->Set(isolate, name,
                           v8::FunctionTemplate::New(isolate, cb));
        };
        add_method("get", &usp_get);
        add_method("getAll", &usp_get_all);
        add_method("has", &usp_has);
        add_method("set", &usp_set);
        add_method("append", &usp_append);
        add_method("delete", &usp_delete);
        add_method("toString", &usp_to_string);
        v8::Local<v8::Function> function;
        if (!usp_tpl->GetFunction(context).ToLocal(&function) ||
            !global->Set(context, v8_string(isolate, "URLSearchParams"), function).FromMaybe(false)) return false;
    }
    return true;
}

bool PageState::Installation::files_and_observers() {
    // M11-8 Blob / File / FileReader. Blob/File expose immutable fields
    // and Promise-returning readers; FileReader is a plain JS instance
    // backed by a generation-owned state and completes on run_jobs().
    {
        v8::Local<v8::Value> blob_data =
            v8::External::New(isolate, document, kBlobTag);
        v8::Local<v8::FunctionTemplate> blob_tpl =
            v8::FunctionTemplate::New(isolate, &blob_constructor);
        blob_tpl->SetClassName(
            v8::String::NewFromUtf8Literal(isolate, "Blob"));
        v8::Local<v8::ObjectTemplate> blob_proto =
            blob_tpl->PrototypeTemplate();
        blob_proto->Set(isolate, "slice",
                        v8::FunctionTemplate::New(
                            isolate, &blob_slice, blob_data));
        blob_proto->Set(isolate, "text",
                        v8::FunctionTemplate::New(
                            isolate, &blob_text, blob_data));
        blob_proto->Set(isolate, "arrayBuffer",
                        v8::FunctionTemplate::New(
                            isolate, &blob_array_buffer, blob_data));
        v8::Local<v8::FunctionTemplate> file_tpl =
            v8::FunctionTemplate::New(isolate, &file_constructor);
        file_tpl->SetClassName(
            v8::String::NewFromUtf8Literal(isolate, "File"));
        file_tpl->Inherit(blob_tpl);
        v8::Local<v8::Function> blob_fn;
        if (!blob_tpl->GetFunction(context).ToLocal(&blob_fn)) return false;
        document->set_blob_constructor(isolate, blob_fn);
        if (!register_runtime_blob_constructor(isolate, context, blob_fn)) return false;
        if (!global->Set(context, v8_string(isolate, "Blob"), blob_fn).FromMaybe(false)) return false;
        v8::Local<v8::Function> file_fn;
        v8::Local<v8::Value> file_prototype;
        if (!file_tpl->GetFunction(context).ToLocal(&file_fn) ||
            !file_fn->Get(context, v8_string(isolate, "prototype"))
                 .ToLocal(&file_prototype) ||
            !file_prototype->IsObject() ||
            !register_runtime_file_prototype(
                isolate, context, file_prototype.As<v8::Object>())) return false;
        if (!global->Set(context, v8_string(isolate, "File"), file_fn).FromMaybe(false)) return false;
        v8::Local<v8::FunctionTemplate> reader_tpl =
            v8::FunctionTemplate::New(
                isolate, &file_reader_constructor, blob_data);
        reader_tpl->SetClassName(
            v8::String::NewFromUtf8Literal(isolate, "FileReader"));
        v8::Local<v8::ObjectTemplate> reader_proto =
            reader_tpl->PrototypeTemplate();
        const auto add_reader_method = [&](const char* name,
                                           v8::FunctionCallback cb) {
            reader_proto->Set(
                isolate, name, v8::FunctionTemplate::New(isolate, cb));
        };
        add_reader_method("addEventListener",
                          &file_reader_add_event_listener);
        add_reader_method("removeEventListener",
                          &file_reader_remove_event_listener);
        add_reader_method("dispatchEvent",
                          &file_reader_dispatch_event);
        add_reader_method("readAsText", &file_reader_read_as_text);
        add_reader_method("readAsArrayBuffer",
                          &file_reader_read_as_array_buffer);
        add_reader_method("abort", &file_reader_abort);
        v8::Local<v8::Function> function;
        if (!reader_tpl->GetFunction(context).ToLocal(&function) ||
            !global->Set(context, v8_string(isolate, "FileReader"), function).FromMaybe(false)) return false;
    }

    // M11-5 global MutationObserver: constructor + prototype methods.
    // Per-instance state lives in a private external slot; the constructor
    // carries the owning DocumentHost as its FunctionTemplate data.
    {
        v8::Local<v8::FunctionTemplate> mo_tpl =
            v8::FunctionTemplate::New(
                isolate, &mutation_observer_constructor,
                v8::External::New(isolate, page.document_host_,
                                  kMutationObserverTag));
        mo_tpl->SetClassName(v8::String::NewFromUtf8Literal(
            isolate, "MutationObserver"));
        v8::Local<v8::ObjectTemplate> mo_proto =
            mo_tpl->PrototypeTemplate();
        mo_proto->Set(
            isolate, "observe",
            v8::FunctionTemplate::New(isolate, &mo_observe));
        mo_proto->Set(
            isolate, "disconnect",
            v8::FunctionTemplate::New(isolate, &mo_disconnect));
        mo_proto->Set(
            isolate, "takeRecords",
            v8::FunctionTemplate::New(isolate, &mo_take_records));
        v8::Local<v8::Function> function;
        if (!mo_tpl->GetFunction(context).ToLocal(&function) ||
            !global->Set(context, v8_string(isolate, "MutationObserver"), function).FromMaybe(false)) return false;
    }
    return true;
}

bool PageState::Installation::compatibility() {
    // M8-4 global atob / btoa (minimal standard Base64).
    if (!install_global_function(isolate, context, global, "btoa",
                            &btoa_callback)) return false;
    if (!install_global_function(isolate, context, global, "atob",
                            &atob_callback)) return false;

    if (!install_browser_compatibility(isolate, context, base_url)) return false;
    if (!install_window_presence_functions(isolate, context) ||
        !install_window_error_support(isolate, context) ||
        !install_window_shell_objects(isolate, context, page.host_objects_)) return false;
    if (!install_window_public_data_tracing(isolate, context)) return false;
    return true;
}

}  // namespace iv8
