"""Page mode is the only API-access logging interface."""

import json
import threading

import pytest

import liv8
from debug_log_capture import operation_lines


pytestmark = pytest.mark.skipif(
    not getattr(liv8, "_v8_linked", False), reason="requires a V8-linked build")
BASE = "https://monitoring-mode.test/page/"
HTML = "<html><head></head><body><div id='original'></div></body></html>"
PUMPS = [
    ("run_timers", "setTimeout(() => navigator.userAgent, 0)", (), None),
    ("run_jobs", "queueMicrotask(() => navigator.userAgent)", (), None),
    ("run_animation_frame", "requestAnimationFrame(() => navigator.userAgent)", (), None),
    ("run_idle_callbacks", "requestIdleCallback(() => navigator.userAgent)", (), None),
    ("tick", "setTimeout(() => navigator.userAgent, 0)", (), True),
    ("advance", "setTimeout(() => navigator.userAgent, 5)", (5,), True),
    ("run_until_idle", "setTimeout(() => navigator.userAgent, 5)", (), True),
]


@pytest.mark.parametrize("options", [{}, {"mode": "prod"}], ids=["default", "prod"])
def test_fresh_page_and_default_load_do_not_enable_or_print_monitoring(capsys, options):
    with liv8.Page(**options) as page:
        assert isinstance(page.eval("navigator.userAgent"), str)
        page.load("<script>navigator.userAgent</script>", BASE)
        assert capsys.readouterr().out == ""
        report = page._native._drain_debug_log()
        assert not report["enabled"] and report["events"] == []


def test_debug_constructor_observes_eval_before_the_first_load(capsys):
    with liv8.Page(mode="debug") as page:
        assert capsys.readouterr().out == ""
        assert page.eval("navigator.hardwareConcurrency") == 8
        assert capsys.readouterr().out.splitlines() == [
            "[<eval>:1:1] GET window.navigator -> <Navigator>",
            "[<eval>:1:11] GET navigator.hardwareConcurrency -> 8",
        ]
        assert page._native._drain_debug_log()["events"] == []
        with pytest.raises(liv8.JSError) as caught:
            page.eval("navigator.userAgent; throw new Error('before-load')", name="before-load.js")
        assert caught.value.message == "before-load"
        assert caught.value.resource_name == "before-load.js"
        assert "GET navigator.userAgent" in capsys.readouterr().out
        assert page.ready_state == "complete"


def test_constructor_mode_coexists_with_positional_environment(capsys):
    with liv8.Page({"userAgent": "constructor-mode-agent"}, mode="debug") as page:
        for load_first in [False, True]:
            if load_first:
                page.load(HTML, BASE)
            assert page.eval("navigator.userAgent") == "constructor-mode-agent"
            assert 'GET navigator.userAgent -> "constructor-mode-agent"' in capsys.readouterr().out


def test_empty_debug_load_has_no_environment_bootstrap_noise(capsys):
    with liv8.Page(mode="debug") as page:
        page.load(HTML, BASE)
        output = capsys.readouterr().out
        assert output == ""
        report = page._native._drain_debug_log()
        assert report["enabled"] and "filter_object_types" not in report
        assert report["events"] == []


def test_debug_load_prints_inline_resource_and_host_script_use_in_order(capsys):
    html = """<html><head>
        <script>navigator.userAgent;</script>
        <script src="external.js"></script>
        </head><body></body></html>"""
    with liv8.Page(mode="debug") as page:
        page.load(html, BASE,
                  resources={BASE + "external.js": "screen.width;"},
                  scripts=[{"name": "host-script.js", "code": "history.length;"}])
        output = capsys.readouterr().out
        assert output.index("GET navigator.userAgent") < output.index("GET screen.width")
        assert output.index("GET screen.width") < output.index("GET history.length")
        assert page.ready_state == "complete"
        assert page._native._drain_debug_log()["events"] == []


def test_debug_observes_user_api_access_inside_load_lifecycle_listeners(capsys):
    html = """<html><head><script>
        document.addEventListener('DOMContentLoaded', event => {
            globalThis.contentReady = event.type;
            navigator.hardwareConcurrency;
        });
        addEventListener('load', event => {
            globalThis.windowReady = event.type;
            screen.width;
        });
        </script></head><body></body></html>"""
    with liv8.Page(mode="debug") as page:
        page.load(html, BASE)
        output = capsys.readouterr().out
        assert output.count("GET navigator.hardwareConcurrency") == 1
        assert output.count("GET screen.width") == 1
        assert page.eval("contentReady === 'DOMContentLoaded' && windowReady === 'load'")
        assert page._native._drain_debug_log()["events"] == []


def test_debug_eval_streams_actual_values_and_does_not_repeat_prior_events(capsys):
    with liv8.Page(mode="debug") as page:
        page.load(HTML, BASE)
        capsys.readouterr()
        assert page.eval("navigator.hardwareConcurrency", name="debug-eval.js") == 8
        output = capsys.readouterr().out
        assert "GET navigator.hardwareConcurrency -> 8" in output
        assert page._native._drain_debug_log()["events"] == []
        assert page.eval("2 + 3") == 5
        assert capsys.readouterr().out == ""
        value = page.eval("navigator")
        assert isinstance(value, liv8.JSValue) and value.context_alive
        assert "GET window.navigator" in capsys.readouterr().out


def test_debug_script_src_get_and_set_print_the_complete_url_and_prod_stays_quiet(capsys):
    url = "https://cdn.example.test/library/" + "runtime-module-" * 40 + "?token=" + "abcdef0123456789" * 20 + "#tail"
    setup = "globalThis.long_script=document.createElement('script');long_script.src=" + json.dumps(url)
    with liv8.Page(mode="debug") as page:
        page.load(HTML, BASE)
        assert capsys.readouterr().out == ""
        page.eval(setup)
        setters = [line for line in operation_lines(capsys.readouterr().out) if line.startswith("SET script.src = ")]
        assert len(setters) == 1 and json.loads(setters[0][len("SET script.src = "):]) == url
        assert page.eval("long_script.src") == url
        output = operation_lines(capsys.readouterr().out)
        assert len(output) == 1 and output[0].startswith("GET script.src -> ")
        assert json.loads(output[0][len("GET script.src -> "):]) == url
    with liv8.Page(mode="prod") as page:
        page.load(HTML, BASE)
        page.eval(setup)
        assert page.eval("long_script.src") == url
        assert capsys.readouterr().out == ""


@pytest.mark.parametrize("load_first", [False, True], ids=["before-load", "after-load"])
@pytest.mark.parametrize("method,setup,arguments,expected", PUMPS,
                         ids=[entry[0] for entry in PUMPS])
def test_debug_prints_callback_api_use_after_every_event_pump(
        capsys, method, setup, arguments, expected, load_first):
    with liv8.Page(mode="debug") as page:
        if load_first:
            page.load(HTML, BASE)
        page.eval(setup)
        capsys.readouterr()
        assert getattr(page, method)(*arguments) is expected
        output = capsys.readouterr().out
        assert output.count("GET navigator.userAgent") == 1
        assert page._native._drain_debug_log()["events"] == []
        getattr(page, method)(*arguments)
        assert capsys.readouterr().out == ""


@pytest.mark.parametrize("method,arguments", [
    ("eval", ("navigator.userAgent",)),
    *[(entry[0], entry[2]) for entry in PUMPS],
])
def test_debug_flushes_before_propagating_the_same_native_exception(
        capsys, monkeypatch, method, arguments):
    with liv8.Page(mode="debug") as page:
        page.load(HTML, BASE)
        capsys.readouterr()
        native = page._native
        failure = liv8.JSError("Error", "native execution failed", "original stack",
                              "failed-pump.js", 7, 11)

        def fail_after_api_use(*unused_arguments, **unused_keywords):
            native.eval("navigator.userAgent", False, "failed-pump.js")
            raise failure

        class FailingNative:
            def __getattr__(self, name):
                return fail_after_api_use if name == method else getattr(native, name)

        monkeypatch.setattr(page, "_native", FailingNative())
        with pytest.raises(liv8.JSError) as caught:
            getattr(page, method)(*arguments)
        assert caught.value is failure
        assert "GET navigator.userAgent" in capsys.readouterr().out
        assert page._native._drain_debug_log()["events"] == []


def test_rejected_busy_eval_does_not_drain_an_active_call_trace(capsys, monkeypatch):
    with liv8.Page(mode="debug") as page:
        page.load(HTML, BASE)
        capsys.readouterr()
        native = page._native
        native.eval("navigator.userAgent", False, "active-thread.js")
        failure = liv8.JSContextBusyError("an operation is already active")
        drains = []
        class BusyNative:
            def __getattr__(self, name):
                if name == "eval":
                    def reject(*args):
                        raise failure
                    return reject
                if name == "_drain_debug_log":
                    def drain():
                        drains.append(True)
                        return native._drain_debug_log()
                    return drain
                return getattr(native, name)
        monkeypatch.setattr(page, "_native", BusyNative())
        with pytest.raises(liv8.JSContextBusyError) as caught:
            page.eval("screen.width")
        assert caught.value is failure
        assert drains == [] and capsys.readouterr().out == ""
        pending = native._drain_debug_log()["events"]
        assert any(e["member"] == "userAgent" and e["outcome"] == "returned" for e in pending)


@pytest.mark.parametrize("throws", [False, True], ids=["return", "exception"])
def test_stdout_failure_preserves_original_eval_result_or_error(capsys, monkeypatch, throws):
    with liv8.Page(mode="debug") as page:
        page.load(HTML, BASE)
        capsys.readouterr()
        native = page._native
        original_errors, output_attempts = [], []

        def record_eval(*arguments):
            try:
                return native.eval(*arguments)
            except liv8.JSError as error:
                original_errors.append(error)
                raise

        def fail_print(*arguments, **unused_keywords):
            output_attempts.append(arguments)
            raise OSError("stdout is unavailable")

        class RecordingNative:
            def __getattr__(self, name):
                return record_eval if name == "eval" else getattr(native, name)

        monkeypatch.setattr(page, "_native", RecordingNative())
        with monkeypatch.context() as output_patch:
            output_patch.setattr("builtins.print", fail_print)
            if throws:
                with pytest.raises(liv8.JSError) as caught:
                    page.eval("navigator.userAgent; throw new TypeError('output sentinel')",
                              name="mode-output-error.js")
                assert caught.value is original_errors[0]
                assert caught.value.name == "TypeError"
                assert caught.value.message == "output sentinel"
                assert caught.value.resource_name == "mode-output-error.js"
            else:
                assert page.eval("navigator.hardwareConcurrency") == 8
        assert output_attempts
        assert any("GET navigator." in str(arguments[0]) for arguments in output_attempts)
        assert page._native._drain_debug_log()["events"] == []


def test_debug_eval_logs_throwing_native_entry_before_raising_js_error(capsys):
    with liv8.Page(mode="debug") as page:
        page.load(HTML, BASE)
        capsys.readouterr()
        with pytest.raises(liv8.JSError) as caught:
            page.eval("document.body.appendChild(1)", name="mode-native-error.js")
        assert caught.value.name == "TypeError"
        assert caught.value.resource_name == "mode-native-error.js"
        output = capsys.readouterr().out
        assert "appendChild(1)" in output and "!! TypeError:" in output
        assert page._native._drain_debug_log()["events"] == []
        assert page.eval("6 * 7") == 42


@pytest.mark.parametrize("script_kind", ["inline", "resource", "host"])
def test_debug_failed_load_still_prints_earlier_api_entries(capsys, script_kind):
    code = "navigator.userAgent; throw new Error('mode-load-failure')"
    html, options = HTML, {}
    if script_kind == "inline":
        html = "<script>" + code + "</script>"
        resource_name = BASE + "#inline-script-1"
    elif script_kind == "resource":
        html = '<script src="failure.js"></script>'
        resource_name = BASE + "failure.js"
        options["resources"] = {resource_name: code}
    else:
        resource_name = "mode-host-failure.js"
        options["scripts"] = [{"name": resource_name, "code": code}]
    with liv8.Page(mode="debug") as page:
        with pytest.raises(liv8.JSError) as caught:
            page.load(html, BASE, **options)
        assert caught.value.name == "Error"
        assert caught.value.message == "mode-load-failure"
        assert caught.value.resource_name == resource_name
        assert page.ready_state == "loading"
        assert "GET navigator.userAgent" in capsys.readouterr().out
        assert page._native._drain_debug_log()["events"] == []


def test_debug_prints_before_python_result_conversion_failure(capsys):
    with liv8.Page(mode="debug") as page:
        page.load(HTML, BASE)
        capsys.readouterr()
        with pytest.raises(liv8.JSConversionError):
            page.eval("navigator.userAgent; (() => 1)", to_py=True)
        assert "GET navigator.userAgent" in capsys.readouterr().out
        assert page._native._drain_debug_log()["events"] == []


def test_constructor_debug_mode_survives_repeated_reload(capsys):
    with liv8.Page(mode="debug") as page:
        assert capsys.readouterr().out == ""
        for _ in range(2):
            page.load("<script>screen.width</script>", BASE)
            output = capsys.readouterr().out
            assert output.count("GET screen.width") == 1
            page.eval("navigator.userAgent")
            assert "GET navigator.userAgent" in capsys.readouterr().out
            assert page._native._drain_debug_log()["events"] == []


def test_constructor_prod_stays_quiet_across_repeated_reload(capsys):
    with liv8.Page(mode="prod") as page:
        for _ in range(2):
            page.load("<script>navigator.userAgent</script>", BASE)
            page.eval("screen.width")
            report = page._native._drain_debug_log()
            assert not report["enabled"] and report["events"] == []
            assert capsys.readouterr().out == ""


def test_debug_reload_discards_preexisting_internal_batch_without_bootstrap_noise(capsys):
    with liv8.Page(mode="debug") as page:
        page._native.eval("navigator.userAgent", False, "internal-test.js")
        page.load(HTML, BASE)
        assert capsys.readouterr().out == ""
        report = page._native._drain_debug_log()
        assert report["enabled"] and report["events"] == []
        page.eval("screen.width")
        assert "GET screen.width" in capsys.readouterr().out


def test_prod_does_not_disable_separate_call_watch_channel(capsys):
    with liv8.Page(mode="prod") as page:
        page.watch_apis(["document.querySelector"])
        page.load(HTML, BASE)
        page.eval("document.querySelector('#original')")
        assert [hit["path"] for hit in page.read_watch_api_hits()] == ["document.querySelector"]
        assert not page._native._drain_debug_log()["enabled"]
        assert capsys.readouterr().out == ""


def test_debug_emits_more_than_default_trace_capacity_without_dropping(capsys):
    with liv8.Page(mode="debug") as page:
        page.load(HTML, BASE)
        page.eval("globalThis.cachedNavigator=navigator")
        capsys.readouterr()
        assert page.eval("for (let index=0;index<10025;index++) cachedNavigator.userAgent; 42") == 42
        output = capsys.readouterr().out
        assert output.count("GET navigator.userAgent") == 10025
        report = page._native._drain_debug_log()
        assert report["events"] == [] and report["dropped_events"] == 0
        assert "dropped" not in output.lower()


def test_debug_and_prod_modes_are_independent_between_pages(capsys):
    with liv8.Page(mode="debug") as debug_page, liv8.Page(mode="prod") as prod_page:
        debug_page.load(HTML, BASE)
        prod_page.load(HTML, BASE)
        capsys.readouterr()
        prod_page.eval("navigator.language")
        assert capsys.readouterr().out == ""
        debug_page.eval("screen.width")
        output = capsys.readouterr().out
        assert "GET screen.width" in output and "navigator.language" not in output
        assert debug_page._native._drain_debug_log()["events"] == []
        assert prod_page._native._drain_debug_log()["events"] == []


@pytest.mark.parametrize("constructor_mode", ["debug", "prod"])
@pytest.mark.parametrize("load_mode", ["debug", "prod", None])
def test_removed_load_mode_is_rejected_without_reloading_or_changing_logging(
        capsys, constructor_mode, load_mode):
    with liv8.Page(mode=constructor_mode) as page:
        page.load(HTML, BASE)
        page.eval("globalThis.preserved=19")
        capsys.readouterr()
        with pytest.raises(TypeError, match="mode"):
            page.load("<script>throw Error('must not execute')</script>",
                      "https://must-not-load.test/", mode=load_mode)
        assert page.eval("preserved") == 19 and page.ready_state == "complete"
        assert page.eval("location.href") == BASE
        assert page.eval("document.getElementById('original') !== null")
        capsys.readouterr()
        page.eval("navigator.userAgent")
        output = capsys.readouterr().out
        assert ("GET navigator.userAgent" in output) is (constructor_mode == "debug")
        report = page._native._drain_debug_log()
        assert report["enabled"] is (constructor_mode == "debug")
        assert report["events"] == []


def test_load_rejects_a_fifth_positional_argument_without_reloading(capsys):
    with liv8.Page() as page:
        page.load(HTML, BASE)
        page.eval("globalThis.preserved=23")
        with pytest.raises(TypeError):
            page.load(HTML, BASE, None, None, "debug")
        assert page.eval("preserved") == 23
        assert not page._native._drain_debug_log()["enabled"]
        assert capsys.readouterr().out == ""


@pytest.mark.parametrize("competing_operation", [
    "eval", "load_inline", "load_empty", "dispose",
])
def test_debug_execution_owns_trace_until_output_finishes(
        capsys, monkeypatch, competing_operation):
    with liv8.Page(mode="debug") as page:
        page.load(HTML, BASE)
        capsys.readouterr()
        drain_reached = threading.Event()
        allow_drain = threading.Event()
        results, errors = [], []
        emit_trace = page._emit_debug_trace

        def gated_emit():
            if threading.current_thread() is owner:
                # Native execution has returned, but its completed trace still
                # belongs to this public operation until output is finished.
                drain_reached.set()
                if not allow_drain.wait(5):
                    raise AssertionError("debug owner was not released to drain")
            emit_trace()

        def execute_owner():
            try:
                results.append(page.eval("navigator.hardwareConcurrency",
                                         name="debug-owner.js"))
            except BaseException as error:
                errors.append(error)

        monkeypatch.setattr(page, "_emit_debug_trace", gated_emit)
        owner = threading.Thread(target=execute_owner, name="debug-owner")
        owner.start()
        try:
            assert drain_reached.wait(5), "debug owner never reached output"
            with pytest.raises(liv8.JSContextBusyError):
                if competing_operation == "eval":
                    page.eval("screen.width")
                elif competing_operation == "load_inline":
                    page.load("<script>screen.width</script>", BASE)
                elif competing_operation == "load_empty":
                    page.load(HTML, BASE)
                else:
                    page.dispose()
            assert page._debug_trace and not page._native.disposed
            assert capsys.readouterr().out == ""
        finally:
            allow_drain.set()
            owner.join(5)
        assert not owner.is_alive(), "debug owner did not finish output"
        assert errors == [] and results == [8]
        output = capsys.readouterr().out
        assert output.count("GET navigator.hardwareConcurrency -> 8") == 1
        assert "GET screen.width" not in output
        assert page._native._drain_debug_log()["events"] == []
        assert page.eval("navigator.hardwareConcurrency") == 8
        assert "GET navigator.hardwareConcurrency -> 8" in capsys.readouterr().out


@pytest.mark.parametrize("interrupt_type", [KeyboardInterrupt, SystemExit])
def test_output_interrupt_propagates_and_releases_execution_guard(
        capsys, monkeypatch, interrupt_type):
    with liv8.Page(mode="debug") as page:
        page.load(HTML, BASE)
        capsys.readouterr()
        interruption = interrupt_type("debug output was interrupted")

        def interrupt_output(*unused_arguments, **unused_keywords):
            raise interruption

        with monkeypatch.context() as output_patch:
            output_patch.setattr("builtins.print", interrupt_output)
            with pytest.raises(interrupt_type) as caught:
                page.eval("navigator.hardwareConcurrency")
            assert caught.value is interruption
        assert page.eval("21 * 2") == 42
        assert page._native._drain_debug_log()["events"] == []
