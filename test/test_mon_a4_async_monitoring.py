"""MON-A4 observes host Promise results and errors without driving jobs."""

import hashlib
import json
from pathlib import Path

import pytest

import liv8
from debug_log_capture import begin_debug_capture, end_debug_capture, read_debug_capture
from liv8._trace_format import format_access_trace


pytestmark = pytest.mark.skipif(not liv8._v8_linked, reason="requires V8")
BASE = "https://async.test/"
HTML = "<!doctype html><body><div></div></body>"
FIXTURES = Path(__file__).parent / "fixtures" / "mon_a4"


@pytest.fixture
def page():
    with liv8.Page(mode="debug") as instance:
        instance.load(HTML, BASE)
        begin_debug_capture(instance)
        yield instance


def take(instance):
    return read_debug_capture(instance)["async_events"]


@pytest.mark.parametrize("mode", ["prod", "debug"])
def test_chrome_reference_order_identity_and_shape(mode, capsys):
    reference = json.loads((FIXTURES / "chrome.json").read_text(encoding="utf-8"))
    script = (FIXTURES / "probe.js").read_bytes()
    assert hashlib.sha256(script).hexdigest() == reference["sha256"]
    with liv8.Page(mode=mode) as instance:
        instance.load(HTML, BASE)
        instance.eval(script.decode(), name="reference.js")
        assert instance.eval("observed.order", to_py=True) == ["sync"]
        assert instance.run_until_idle(max_steps=24)
        assert instance.eval("observed", to_py=True) == reference["result"]
        output = capsys.readouterr().out
        if mode == "prod":
            assert output == ""
        else:
            assert "Blob.text fulfilled" in output
            assert "scheduler.postTask rejected !! RangeError: sentinel" in output
            assert "scheduler.postTask rejected !! TypeError:" in output
            assert "unhandled" not in output


def test_terminal_state_keeps_origin_even_after_multiple_drains(page):
    page.eval("globalThis.promise = scheduler.postTask(() => 17, {delay: 8})", name="issue.js")
    first = read_debug_capture(page)
    call, = [event for event in first["events"] if event["operation"] == "call"]
    assert call["outcome"] == "returned" and call["return_summary"] == "object"
    assert call["promise_state"] == "pending"
    assert first["pending_promises"] == 1 and first["async_events"] == []
    assert f"<Promise #{call['seq']} pending>" in format_access_trace(first)
    page.advance(7)
    assert take(page) == []
    page.advance(1)
    second = read_debug_capture(page)
    event, = second["async_events"]
    assert event["origin_seq"] == call["seq"]
    for key in ("generation", "object_id", "object_type", "resource_name", "source_kind",
                "label", "member"):
        assert event[key] == call[key]
    assert event["kind"] == "promise" and event["outcome"] == "fulfilled"
    assert event["value_summary"] == "number:17"
    assert second["pending_promises"] == 0
    assert f"PROMISE #{call['seq']} scheduler.postTask fulfilled -> 17" in format_access_trace(second)
    page.run_jobs()
    page.run_timers()
    assert take(page) == []


@pytest.mark.parametrize("expression,member,expected", [
    ("navigator.storage.estimate()", "estimate", "object"),
    ("navigator.storage.persisted()", "persisted", "boolean:false"),
    ("navigator.getInstalledRelatedApps()", "getInstalledRelatedApps", "array"),
    ("navigator.getBattery()", "getBattery", "object"),
    ("new Blob(['abc']).text()", "text", "string:3:abc"),
    ("scheduler.yield()", "yield", "undefined"),
])
def test_native_and_script_callbacks_emit_once(page, expression, member, expected):
    page.eval(expression, name="native.js")
    page.run_until_idle(max_steps=20)
    batch = read_debug_capture(page)
    event, = [item for item in batch["async_events"] if item.get("member") == member]
    source, = [item for item in batch["events"] if item["seq"] == event["origin_seq"]]
    assert source["member"] == member and source["promise_state"] in ("pending", "fulfilled")
    assert event["resource_name"] == "native.js" and event["outcome"] == "fulfilled"
    assert event["value_summary"] == expected
    assert batch["dropped_async_events"] == 0


def test_repeated_api_getter_keeps_actual_pending_promises_and_resets_on_reload(page):
    assert page.eval("navigator.serviceWorker.ready === navigator.serviceWorker.ready")
    report = read_debug_capture(page)
    reads = [event for event in report["events"] if event["member"] == "ready"]
    assert [event["promise_state"] for event in reads] == ["pending", "pending"]
    assert report["pending_promises"] == 2
    page.load(HTML, BASE)
    assert read_debug_capture(page)["pending_promises"] == 0
    page.eval("scheduler.postTask(() => 2)")
    page.run_until_idle()
    result, = take(page)
    assert result["generation"] == reads[0]["generation"] + 1


def test_rejections_do_not_add_handlers_or_consume_capture_buffer(page):
    page.capture_async_errors()
    page.eval("globalThis.failed = scheduler.postTask(0)", name="rejected.js")
    report = read_debug_capture(page)
    event, = report["async_events"]
    assert event["kind"] == "promise" and event["outcome"] == "rejected"
    assert event["unhandled"] is True and event["exception_name"] == "TypeError"
    assert event["exception_message"]
    assert "rejected [unhandled] !! TypeError" in format_access_trace(report)
    error, = page.read_async_errors(clear=False)["errors"]
    assert error["kind"] == "promise" and error["name"] == "TypeError"
    page.eval("failed.catch(() => {})")
    page.run_jobs()
    assert page.read_async_errors()["errors"] == []
    assert take(page) == []


def test_user_rejections_honor_handlers_in_the_same_batch(page):
    page.eval("""Promise.reject(Error("silent")).catch(() => {});
        Promise.resolve(1); Promise.reject("uncaught");
        globalThis.handled = scheduler.postTask(0); handled.catch(() => {});""",
              name="user-reject.js")
    batch = read_debug_capture(page)
    assert len(batch["async_events"]) == 2
    by_kind = {item["kind"]: item for item in batch["async_events"]}
    assert by_kind["promise"]["unhandled"] is False
    user = by_kind["unhandled_rejection"]
    assert user["unhandled"] and user["resource_name"] == "user-reject.js"
    assert user["value_summary"] == "string:8:uncaught"
    assert "silent" not in format_access_trace(batch)
    page.run_jobs()
    assert take(page) == []


@pytest.mark.parametrize("source,pump,kind", [
    ("setTimeout(fail, 0)", "run_timers", "timer"),
    ("queueMicrotask(fail)", "run_jobs", "microtask"),
    ("requestAnimationFrame(fail)", "run_animation_frame", "animation_frame"),
    ("requestIdleCallback(fail)", "run_idle_callbacks", "idle"),
    ("Promise.resolve().then(fail)", "run_jobs", "unhandled_rejection"),
    ("document.addEventListener('evt', fail); document.dispatchEvent(new Event('evt'))",
     None, "listener"),
    ("new MutationObserver(fail).observe(document.body, {attributes:true});"
     "document.body.setAttribute('data-test', '1')", "run_jobs", "mutation_observer"),
    ("new PerformanceObserver(fail).observe({type:'mark'});performance.mark('test')",
     "run_until_idle", "performance_observer"),
])
def test_callback_failures_use_engine_metadata_without_opt_in(page, source, pump, kind):
    page.eval("function fail() { throw new RangeError('broken'); }\n" + source, name="failures.js")
    if pump:
        getattr(page, pump)()
    report = read_debug_capture(page)
    event, = report["async_events"]
    assert event["kind"] == kind
    assert event["exception_name"] == "RangeError"
    assert event["exception_message"] == "broken"
    assert "failures.js" in event["exception_location"]
    assert "failures.js" in event["exception_stack"]
    assert f"ASYNC_ERROR {kind} !! RangeError: broken" in format_access_trace(report)
    assert page.read_async_errors()["errors"] == []
    assert page.eval("3 + 4") == 7


def test_async_rejection_and_synchronous_throw_are_separate(page):
    with pytest.raises(liv8.JSError, match="sync"):
        page.eval("scheduler.postTask(() => { throw Error('async') }); throw Error('sync')",
                  name="two.js")
    assert take(page) == []
    page.run_until_idle()
    record, = take(page)
    assert record["kind"] == "promise" and record["member"] == "postTask"
    assert record["exception_message"] == "async" and record["unhandled"]
    assert "two.js" in record["exception_location"]


def test_no_user_getters_proxy_traps_or_stack_format_during_diagnostics(page):
    page.eval("""globalThis.reads = 0;
      const fail = () => { reads++; throw Error("not diagnostic data"); };
      const error = Error("hidden");
      for (const key of ['stack','message','name','toString'])
        Object.defineProperty(error, key, {get:fail, configurable:true});
      const trap = new Proxy({}, {get:fail, getPrototypeOf:fail, getOwnPropertyDescriptor:fail});
      Error.prepareStackTrace = fail;
      Promise.reject(error);
      Promise.reject(trap);
      Promise.reject({get name(){fail()},get message(){fail()},get stack(){fail()}});
      scheduler.postTask(() => {throw trap;}).catch(() => {});
      setTimeout(() => {throw error;}, 0);
    """)
    page.run_until_idle(max_steps=10)
    report = read_debug_capture(page)
    assert page.eval("reads") == 0
    assert len(report["async_events"]) == 5
    assert all(item["value_summary"] == "object" for item in report["async_events"])
    assert "not diagnostic data" not in format_access_trace(report)


def test_thenables_and_promises_are_never_assimilated_by_metadata(page):
    assert page.eval("""(() => {
      globalThis.calls = 0;
      const value = {get then() { ++calls; return undefined; }};
      const returned = hostProbe.echo(value);
      const original = Promise.resolve(12);
      Object.defineProperty(original, 'then', {get() { ++calls; throw Error('read then'); }});
      return returned === value && hostProbe.echo(original) === original;
    })()""")
    event, = take(page)
    assert event["member"] == "echo" and event["value_summary"] == "number:12"
    assert page.eval("calls") == 0


def test_long_lived_pending_observations_do_not_retain_dead_promises(page):
    page.eval("for (let i=0; i<250; ++i) hostProbe.echo(new Promise(() => {}))")
    assert read_debug_capture(page)["pending_promises"] == 250
    page._native.collect_garbage_for_testing()
    report = read_debug_capture(page)
    assert report["pending_promises"] == 0
    assert report["dropped_async_events"] == 250
    assert read_debug_capture(page)["dropped_async_events"] == 0


def test_bounded_async_channel_and_reset_leave_normal_access_intact(page):
    page.eval("for (let i=0; i<1002; ++i) hostProbe.echo(Promise.resolve(i)); navigator.language")
    report = read_debug_capture(page)
    assert len(report["async_events"]) == 1000
    assert report["dropped_async_events"] == 2
    assert report["events"][-1]["member"] == "language"
    assert format_access_trace(report).endswith("WARNING: 2 async observation(s) dropped.")
    page.eval("scheduler.postTask(() => 1, {delay:20})")
    end_debug_capture(page)
    begin_debug_capture(page)
    page.advance(20)
    assert take(page) == []


def test_page_isolation_and_production_mode_keep_public_error_capture_independent(page, capsys):
    page.eval("scheduler.postTask(() => 1, {delay:20})")
    capsys.readouterr()
    with liv8.Page() as other:
        other.capture_async_errors()
        other.eval("setTimeout(() => { throw Error('isolated'); }, 0)")
        other.run_timers()
        assert other.read_async_errors()["errors"][0]["message"] == "isolated"
        assert capsys.readouterr().out == ""
        assert other._native._drain_debug_log()["async_events"] == []
    assert take(page) == []
    page.dispose()
    page.dispose()


def test_html_origin_retained_after_a_different_script_drives_the_result(page):
    page.load("<body><script>globalThis.p=scheduler.postTask(() => {throw Error('inline')},"
              "{delay:3})</script></body>", BASE)
    initial = read_debug_capture(page)
    call, = [item for item in initial["events"] if item["member"] == "postTask"]
    assert initial["pending_promises"] == 1
    page.eval("p.catch(() => {})", name="handler.js")
    page.advance(3)
    event, = take(page)
    assert event["origin_seq"] == call["seq"]
    assert event["resource_name"] == BASE + "#inline-script-1"
    assert event["source_kind"] == "html_script"
    assert event["unhandled"] is False
    assert "inline-script-1" in event["exception_location"]


def test_distinct_returns_and_adopted_result_require_actual_microtask_checkpoint(page):
    page.eval("""const controls = Promise.withResolvers();
      hostProbe.echo(controls.promise);
      scheduler.postTask(() => controls.promise);
    """, name="origin.js")
    first = read_debug_capture(page)
    assert first["pending_promises"] == 2
    page.run_timers()
    assert take(page) == []
    page.eval("controls.resolve(99)", name="resolve.js")
    direct, = take(page)
    assert direct["member"] == "echo" and direct["value_summary"] == "number:99"
    page.run_jobs()
    adopted, = take(page)
    assert adopted["member"] == "postTask" and adopted["value_summary"] == "number:99"
    assert direct["origin_seq"] != adopted["origin_seq"]
    assert direct["resource_name"] == adopted["resource_name"] == "origin.js"
    assert read_debug_capture(page)["pending_promises"] == 0


def test_dom_exception_uses_native_reason_and_safe_single_line_text(page):
    page.eval(r"""const reason = new DOMException("one\ntwo", "NotAllowedError");
      Object.defineProperty(reason, "message", {get(){throw Error("must not run");}});
      Promise.reject(reason);
    """)
    batch = read_debug_capture(page)
    error, = batch["async_events"]
    assert error["exception_name"] == "NotAllowedError"
    assert error["exception_message"] == "one\ntwo"
    assert format_access_trace(batch).splitlines()[-2:] == [
        r"[<eval>:3:15] ASYNC_ERROR unhandled_rejection !! NotAllowedError: one\ntwo",
        "    at <anonymous> (<eval>:3:15)",
    ]


def test_rejection_and_callback_limits_are_independent_of_public_capture(page):
    page.eval("""for (let i=0; i<1002; ++i) {
      Promise.reject(i);
      queueMicrotask(() => { throw i; });
    }""")
    rejected = read_debug_capture(page)
    assert len(rejected["async_events"]) == 1000
    assert rejected["dropped_async_events"] == 2
    page.run_jobs()
    thrown = read_debug_capture(page)
    assert len(thrown["async_events"]) == 1000
    assert all(event["kind"] == "microtask" for event in thrown["async_events"])
    assert thrown["dropped_async_events"] == 2
    assert page.read_async_errors() == {"errors": [], "dropped_errors": 0, "max_errors": 1000}


def test_watch_channels_still_observe_only_the_original_call(page):
    page.watch_apis(["scheduler.postTask"])
    page.watch_reflect_get(True)
    page.eval("""const task = scheduler.postTask(() => 23);
                task.then(() => {});""", name="watched.js")
    page.run_until_idle()
    assert page.read_watch_api_hits() == [
        {"path": "scheduler.postTask", "type": "call", "resource_name": "watched.js"}
    ]
    assert page.read_reflect_get_hits() == []
    event, = take(page)
    assert event["value_summary"] == "number:23"


def test_many_pending_tasks_complete_independently_across_gc_and_log_drains(page):
    page.eval("""const tasks = Array.from({length: 32}, (_, n) =>
      scheduler.postTask(() => n, {delay: 32 - n}));""")
    report = read_debug_capture(page)
    issued = [item["seq"] for item in report["events"] if item["member"] == "postTask"]
    assert len(issued) == 32
    for expected in reversed(range(32)):
        page._native.collect_garbage_for_testing()
        page.advance(1)
        batch = read_debug_capture(page)
        event, = batch["async_events"]
        assert event["origin_seq"] == issued[expected]
        assert event["value_summary"] == f"number:{expected}"
        assert batch["pending_promises"] == expected and batch["dropped_async_events"] == 0
