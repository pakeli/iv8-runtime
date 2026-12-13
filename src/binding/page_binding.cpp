#include <exception>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include <pybind11/pybind11.h>
#include <pybind11/stl.h>  // M9-2: list[str] <-> std::vector<std::string> for watch_apis

#include "iv8/page_state.h"

namespace py = pybind11;

// Registers the native Page type (M2-1). Kept thin: all lifecycle/host-object
// logic lives in iv8::PageState. Lifecycle errors reuse the exception
// translators registered by register_context (JSContextDisposedError /
// JSContextBusyError) since PageState delegates to the M1 ContextState.
void register_page(py::module_& module) {
    py::register_local_exception_translator([](std::exception_ptr error) {
        try {
            if (error) std::rethrow_exception(error);
        } catch (const iv8::PageSetupError& failure) {
            PyErr_SetString(PyExc_RuntimeError, failure.what());
        }
    });

    py::class_<iv8::PageState>(module, "Page")
        // M11-1: the host-environment baseline arrives as a dict that the Python
        // facade has ALREADY validated and fully resolved (every key present, every
        // value the right type), so this only unpacks it — no defaults, no merging,
        // and no re-validation here. A missing key would be a facade bug, so `cast`
        // is allowed to raise rather than silently substituting a value.
        .def(py::init([](const py::dict& environment, bool debug_global) {
            iv8::HostEnvironment resolved;
            resolved.user_agent = environment["userAgent"].cast<std::string>();
            resolved.app_version = environment["appVersion"].cast<std::string>();
            resolved.device_memory = environment["deviceMemory"].cast<double>();
            const auto user_agent_data = environment["userAgentData"].cast<py::dict>();
            const auto unpack_brands = [](py::handle items) {
                std::vector<iv8::UserAgentBrand> brands;
                for (const auto item : items.cast<py::list>()) {
                    const auto brand = py::reinterpret_borrow<py::dict>(item);
                    brands.push_back({brand["brand"].cast<std::string>(),
                                      brand["version"].cast<std::string>()});
                }
                return brands;
            };
            resolved.user_agent_data_brands = unpack_brands(user_agent_data["brands"]);
            resolved.user_agent_data_mobile = user_agent_data["mobile"].cast<bool>();
            resolved.user_agent_data_platform = user_agent_data["platform"].cast<std::string>();
            resolved.user_agent_data_architecture = user_agent_data["architecture"].cast<std::string>();
            resolved.user_agent_data_bitness = user_agent_data["bitness"].cast<std::string>();
            resolved.user_agent_data_model = user_agent_data["model"].cast<std::string>();
            resolved.user_agent_data_platform_version = user_agent_data["platformVersion"].cast<std::string>();
            resolved.user_agent_data_full_version = user_agent_data["uaFullVersion"].cast<std::string>();
            resolved.user_agent_data_full_version_list = unpack_brands(user_agent_data["fullVersionList"]);
            resolved.user_agent_data_wow64 = user_agent_data["wow64"].cast<bool>();
            resolved.platform = environment["platform"].cast<std::string>();
            resolved.language = environment["language"].cast<std::string>();
            resolved.webdriver = environment["webdriver"].cast<bool>();
            resolved.languages =
                environment["languages"].cast<std::vector<std::string>>();
            resolved.on_line = environment["onLine"].cast<bool>();
            resolved.cookie_enabled = environment["cookieEnabled"].cast<bool>();
            resolved.hardware_concurrency =
                environment["hardwareConcurrency"].cast<int>();
            resolved.app_name = environment["appName"].cast<std::string>();
            resolved.app_code_name =
                environment["appCodeName"].cast<std::string>();
            resolved.product = environment["product"].cast<std::string>();
            resolved.vendor = environment["vendor"].cast<std::string>();
            resolved.vendor_sub = environment["vendorSub"].cast<std::string>();
            resolved.product_sub = environment["productSub"].cast<std::string>();
            resolved.max_touch_points =
                environment["maxTouchPoints"].cast<int>();
            resolved.pdf_viewer_enabled =
                environment["pdfViewerEnabled"].cast<bool>();
            resolved.do_not_track =
                environment["doNotTrack"].cast<std::string>();
            resolved.connection_effective_type =
                environment["connectionEffectiveType"].cast<std::string>();
            resolved.connection_rtt = environment["connectionRtt"].cast<int>();
            resolved.connection_downlink =
                environment["connectionDownlink"].cast<double>();
            resolved.connection_save_data =
                environment["connectionSaveData"].cast<bool>();
            resolved.screen_width = environment["screenWidth"].cast<int>();
            resolved.screen_height = environment["screenHeight"].cast<int>();
            resolved.avail_width = environment["availWidth"].cast<int>();
            resolved.avail_height = environment["availHeight"].cast<int>();
            resolved.avail_left = environment["screenAvailLeft"].cast<int>();
            resolved.avail_top = environment["screenAvailTop"].cast<int>();
            resolved.color_depth = environment["screenColorDepth"].cast<int>();
            resolved.pixel_depth = environment["screenPixelDepth"].cast<int>();
            resolved.device_pixel_ratio =
                environment["devicePixelRatio"].cast<double>();
            resolved.inner_width = environment["innerWidth"].cast<int>();
            resolved.inner_height = environment["innerHeight"].cast<int>();
            resolved.outer_width = environment["outerWidth"].cast<int>();
            resolved.outer_height = environment["outerHeight"].cast<int>();
            resolved.screen_x = environment["screenX"].cast<int>();
            resolved.screen_y = environment["screenY"].cast<int>();
            return std::make_unique<iv8::PageState>(std::move(resolved), debug_global);
        }), py::arg("environment"), py::arg("debug_global") = false)
        .def_property_readonly("disposed", &iv8::PageState::disposed)
        .def("eval", &iv8::PageState::eval, py::arg("source"), py::arg("to_py"),
             py::arg("name"))
        .def("dispose", &iv8::PageState::dispose)
        .def("run_timers", &iv8::PageState::run_timers)
        .def("run_jobs", &iv8::PageState::run_jobs)
        // M11-29 deterministic event-loop facade over timers + microtasks.
        .def("tick", &iv8::PageState::tick)
        .def("advance", &iv8::PageState::advance, py::arg("ms"),
             py::arg("max_steps"))
        .def("run_until_idle", &iv8::PageState::run_until_idle,
             py::arg("max_steps"))
        .def_property_readonly("event_loop_time_ms",
                               &iv8::PageState::event_loop_time_ms)
        // M11-2 manual animation-frame pump (public surface is
        // Page.run_animation_frame()).
        .def("run_animation_frame", &iv8::PageState::run_animation_frame)
        // M11-3 manual idle pump (public surface is Page.run_idle_callbacks()).
        .def("run_idle_callbacks", &iv8::PageState::run_idle_callbacks)
        .def("load", &iv8::PageState::load, py::arg("html"), py::arg("base_url"))
        .def("dispatch_lifecycle_events",
             &iv8::PageState::dispatch_lifecycle_events)
        .def("html_scripts", &iv8::PageState::html_scripts)
        .def("run_html_script", &iv8::PageState::run_html_script, py::arg("index"),
             py::arg("code"), py::arg("name"))
        // M9-1 DevTools attach base (internal; public surface is Page.devtools_url()).
        .def("devtools_enable", &iv8::PageState::devtools_enable)
        .def("devtools_dispatch", &iv8::PageState::devtools_dispatch,
             py::arg("message"))
        // M9-2 watch-apis record面 (internal; public surface is Page.watch_apis /
        // Page.read_watch_api_hits — type validation done in the Python facade).
        .def("watch_apis", &iv8::PageState::watch_apis, py::arg("paths"),
             py::arg("break_on_hit"))
        .def("read_watch_api_hits", &iv8::PageState::read_watch_api_hits)
        // M9-3 internal pause probe (public surface stays Page.watch_apis only).
        .def("devtools_pause_count", &iv8::PageState::devtools_pause_count)
        // Internal GC / ephemeral HostObject lifecycle probes (not on iv8.Page).
        .def("collect_garbage_for_testing",
             &iv8::PageState::collect_garbage_for_testing)
        .def("traced_structure_count", &iv8::PageState::traced_structure_count)
        .def("ephemeral_host_object_count",
             &iv8::PageState::ephemeral_host_object_count)
        // M9-4 Reflect.get monitoring (public surface is Page.watch_reflect_get /
        // Page.read_reflect_get_hits — bool validation done in the Python facade).
        .def("watch_reflect_get", &iv8::PageState::watch_reflect_get,
             py::arg("enabled"), py::arg("break_on_hit"))
        .def("read_reflect_get_hits", &iv8::PageState::read_reflect_get_hits)
        // M9-5 Reflect.has monitoring.
        .def("watch_reflect_has", &iv8::PageState::watch_reflect_has,
             py::arg("enabled"), py::arg("break_on_hit"))
        .def("read_reflect_has_hits", &iv8::PageState::read_reflect_has_hits)
        // M10-1 Reflect.ownKeys monitoring.
        .def("watch_reflect_ownkeys", &iv8::PageState::watch_reflect_ownkeys,
             py::arg("enabled"), py::arg("break_on_hit"))
        .def("read_reflect_ownkeys_hits",
             &iv8::PageState::read_reflect_ownkeys_hits)
        // M10-2 Object.keys monitoring.
        .def("watch_object_keys", &iv8::PageState::watch_object_keys,
             py::arg("enabled"), py::arg("break_on_hit"))
        .def("read_object_keys_hits", &iv8::PageState::read_object_keys_hits)
        // Private transport for mode-controlled logging in the Page facade.
        .def("_set_debug_logging", &iv8::PageState::set_debug_logging,
             py::arg("enabled"))
        .def("_drain_debug_log", &iv8::PageState::drain_debug_log)
        .def("read_navigation_requests", &iv8::PageState::read_navigation_requests,
             py::arg("clear"))
        .def("capture_async_errors", &iv8::PageState::capture_async_errors,
             py::arg("enabled"))
        .def("read_async_errors", &iv8::PageState::read_async_errors,
             py::arg("clear"));
}
