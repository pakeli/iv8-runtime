"""MON-A5 user source positions, selective stacks and per-batch folding."""

import copy
import hashlib
import json
from pathlib import Path
import re

import pytest

import liv8
from debug_log_capture import begin_debug_capture, read_debug_capture
from liv8._trace_format import format_access_trace


FIXTURES = Path(__file__).parent / "fixtures" / "mon_a5"
BASE = "https://positions.test/"
HTML = "<!doctype html><body><div></div></body>"
pytestmark = pytest.mark.skipif(not liv8._v8_linked, reason="requires V8")


@pytest.fixture
def page():
    with liv8.Page(mode="debug") as instance:
        instance.load(HTML, BASE)
        instance.eval("const nav=navigator, langs=nav.languages, style=document.querySelector('div').style",
                      name="setup.js")
        begin_debug_capture(instance)
        yield instance


def test_single_line_columns_and_stack_match_chrome(page):
    reference = json.loads((FIXTURES / "chrome.json").read_text(encoding="utf-8"))
    for filename, digest in reference["sha256"].items():
        assert hashlib.sha256((FIXTURES / filename).read_bytes()).hexdigest() == digest
    page.eval((FIXTURES / "probe.js").read_text(encoding="utf-8"), name="probe.js")
    report = read_debug_capture(page)
    events = [event for event in report["events"] if event["label"] == "navigator"]
    assert len(events) == len(reference["readings"])
    for event, sample in zip(events, reference["readings"]):
        location = event["location"]
        assert location["script_id"] > 0 and location["script_name"] == "probe.js"
        assert event["member"] == sample["key"]
        assert [location["function_name"], location["line"], location["column"]] == sample["frames"][0]
        if event["member"] == "missingA5":
            assert [[frame["function_name"], frame["line"], frame["column"]]
                    for frame in event["call_stack"]] == sample["frames"]
        else:
            assert "call_stack" not in event
    assert format_access_trace(report).splitlines()[3:7] == [
        "[probe.js:2:63] GET navigator.missingA5 -> undefined",
        "    at readKeys (probe.js:2:63)",
        "    at runProbe (probe.js:5:10)",
        "    at <anonymous> (probe.js:7:1)",
    ]


def test_real_caller_wins_over_eval_resource_and_method_read(page):
    page.eval("function fetchSite() { return nav.language; }", name="library.js")
    page.eval("fetchSite();", name="caller.js")
    event, = read_debug_capture(page)["events"]
    assert event["resource_name"] == "caller.js"
    assert event["location"]["script_name"] == "library.js"
    assert event["location"]["function_name"] == "fetchSite"
    page.eval("const cached = nav.javaEnabled;\ncached.call(nav)", name="cached.js")
    assert read_debug_capture(page, format="text") == (
        "[cached.js:2:8] CALL navigator.javaEnabled() -> false")


def test_html_external_and_inline_sources_and_reload(page):
    for index in range(2):
        base = f"{BASE}document{index}/"
        page.load('<script src="lib.js"></script><script>readTitle()</script>', base,
                  resources={base + "lib.js": "function readTitle(){return document.absentTitle}"})
        events = read_debug_capture(page)["events"]
        event, = [item for item in events if item["member"] == "absentTitle"]
        assert event["generation"] == index + 3
        assert event["source_kind"] == "html_script"
        assert event["location"]["script_name"] == base + "lib.js"
        assert [frame["script_name"] for frame in event["call_stack"]] == [
            base + "lib.js", base + "#inline-script-1"]


def test_normal_operations_and_false_queries_remain_single_line(page):
    page.eval("""nav.language; document.cookie="a=1"; console.log("ok"); nav.javaEnabled;
        "never" in nav; Object.getOwnPropertyDescriptor(nav, "never"); Reflect.ownKeys(nav);
        Object.defineProperty(langs,"ownUndefined",{value:undefined}); langs.ownUndefined;""",
              name="normal.js")
    report = read_debug_capture(page)
    assert {"get", "get_method", "call", "set", "has", "get_own_property_descriptor",
            "own_keys", "define_property"} <= {event["operation"] for event in report["events"]}
    assert not any("call_stack" in event for event in report["events"])
    lines = format_access_trace(report).splitlines()
    assert len(lines) == len(report["events"])
    assert all(re.match(r"^\[normal\.js:[1-9]\d*:[1-9]\d*\] ", line) for line in lines)
    assert any('CALL console.log("ok") -> undefined' in line for line in lines)


def test_undefined_is_not_evidence_of_absence_or_an_extra_get(page):
    page.eval("""
        let reads = 0;
        Object.defineProperty(langs, 'disappears', {configurable:true, get(){
          ++reads; delete this.disappears; return undefined;
        }});
        langs[0] = undefined;
        langs[0]; langs[8]; langs.disappears; langs.disappears; langs[Symbol.asyncIterator];
        nav[Symbol.iterator]; nav[Symbol("custom")];
    """, name="absent.js")
    records = read_debug_capture(page)["events"]
    actual = [(event["member"], bool(event.get("call_stack"))) for event in records
              if event["operation"] in ("get", "get_probe")]
    assert actual == [("0", False), ("8", True), ("disappears", False), ("disappears", True),
                      ("Symbol.asyncIterator", True), ("Symbol.iterator", True), ("Symbol(custom)", True)]
    assert page.eval("reads") == 1


def test_unknown_proxy_prototype_does_not_trigger_diagnostic_reads(page):
    page.eval("""const effects = [];
        Object.setPrototypeOf(langs, new Proxy({}, {
          get() { effects.push("get"); },
          has() { effects.push("has"); },
          getOwnPropertyDescriptor() { effects.push("describe"); },
          getPrototypeOf() { effects.push("prototype"); }
        }));
        langs.absent;
    """, name="proxy.js")
    event, = read_debug_capture(page)["events"]
    assert event["value_summary"] == "undefined" and "call_stack" not in event
    assert page.eval("effects", to_py=True) == ["get"]


@pytest.mark.parametrize("operation,member", [
    ("nav.userAgent=7", "userAgent"),
    ("try { Navigator.prototype.javaEnabled.call({}); } catch {}", "javaEnabled"),
    ("try { hostProbe.add(Symbol(), 2); } catch {}", "add"),
    ("try { Object.defineProperty(window,'top',{value:42}); } catch {}", "top"),
    ("Reflect.set(Object.freeze(langs),'extra',8)", "extra"),
])
def test_exception_and_write_attempt_include_the_user_stack(page, operation, member):
    page.eval(f"function inner(){{ {operation}; }} function outer(){{inner()}} outer()",
              name="priority.js")
    report = read_debug_capture(page)
    event, = [item for item in report["events"] if item.get("call_stack")]
    assert event["member"] == member
    assert event["operation"] == "set_attempt" or event["outcome"] == "threw"
    assert [frame["function_name"] for frame in event["call_stack"]] == ["inner", "outer", ""]
    assert event["location"] == event["call_stack"][0]


def test_limit_applies_to_user_frames_and_preserves_recursion(page):
    page.eval("""function recur(depth) {
      if (!depth) return nav.noSuchKey;
      return recur(depth - 1);
    } recur(20)""", name="deep.js")
    record, = read_debug_capture(page)["events"]
    assert len(record["call_stack"]) == 5
    assert all(frame["function_name"] == "recur" for frame in record["call_stack"])
    assert [frame["line"] for frame in record["call_stack"]] == [2, 3, 3, 3, 3]


def test_bridge_frames_are_filtered_by_id_not_file_name(page):
    page.eval("""function bridge(){
      style.getPropertyValue("color");
      try { style.getPropertyValue({toString(){throw Error("error");}}); } catch {}
      Object.prototype.toString.call(nav);
      window.postMessage("data","*");
    }
    bridge()""", name="iv8-browser-compatibility.js")
    records = read_debug_capture(page)["events"]
    assert all(event["location"]["function_name"] == "bridge" for event in records)
    failure, = [event for event in records if event.get("outcome") == "threw"]
    assert [frame["function_name"] for frame in failure["call_stack"]] == ["bridge", ""]
    assert all(frame["script_name"] == "iv8-browser-compatibility.js" for frame in failure["call_stack"])


def test_stack_folding_keeps_order_and_distinguishes_callers_and_batches(capsys):
    with liv8.Page(mode="debug") as instance:
        instance.eval("""const nav=navigator;
          function read(){return nav.missing;}
          function left(){read()}
          function right(){read()}
          function repeat(){for(let i=0;i<3;i++){left();right()}}
        """, name="library.js")
        capsys.readouterr()
        for _ in range(2):
            instance.eval("repeat()", name="call.js")
            output = capsys.readouterr().out
            assert output.count("GET navigator.missing -> undefined") == 6
            assert output.count("    at read (") == 2
            assert output.count("    at left (") == output.count("    at right (") == 1
            assert output.index("    at left (") < output.index("    at right (")
            assert output.count("    at <anonymous> (call.js:1:1)") == 2


def test_repeated_hot_location_reuses_materialized_frame_and_resets_at_drain(page):
    page.eval("for(let i=0;i<2000;i++) nav.locationProbe", name="loop.js")
    report = read_debug_capture(page)
    events = report["events"]
    assert len(events) == 2000 and report["dropped_events"] == 0
    assert len({id(event["location"]) for event in events}) == 1
    before = copy.deepcopy(report)
    rendered = format_access_trace(report)
    assert rendered.count("GET navigator.locationProbe") == 2000
    assert rendered.count("    at ") == 1
    assert format_access_trace(report) == rendered and report == before


def test_unnamed_eval_is_not_misattributed_to_parent_and_source_url_is_used(page):
    page.eval('eval("nav.language"); new Function("return nav.language")()', name="parent.js")
    assert read_debug_capture(page, format="text").splitlines() == [
        '[unknown] GET navigator.language -> "en-US"',
        '[unknown] GET navigator.language -> "en-US"',
    ]
    page.eval(r'eval("nav.language;\n//# sourceURL=virtual.js")', name="parent.js")
    assert read_debug_capture(page, format="text") == '[virtual.js:1:5] GET navigator.language -> "en-US"'


def test_bound_native_callback_does_not_invent_the_registration_site(page):
    page.eval("setTimeout(nav.javaEnabled.bind(nav), 0)", name="register.js")
    read_debug_capture(page)
    page.run_timers()
    assert read_debug_capture(page, format="text") == "[unknown] CALL navigator.javaEnabled() -> false"


def test_location_labels_and_frames_do_not_forge_extra_output_lines(page):
    page.eval("nav.missing", name="bad]\nname\u2028.js")
    lines = read_debug_capture(page, format="text").splitlines()
    assert lines == [
        r"[bad\u005d\nname\u2028.js:1:5] GET navigator.missing -> undefined",
        r"    at <anonymous> (bad\u005d\nname\u2028.js:1:5)",
    ]


@pytest.mark.parametrize("mode", ["debug", "prod"])
def test_collection_does_not_access_error_formatters_or_change_js_behavior(mode, capsys):
    with liv8.Page(mode=mode) as instance:
        result = instance.eval("""(() => {
          let traps=0;
          Error.prepareStackTrace = () => { traps++; throw Error("unexpected"); };
          Error.stackTraceLimit = 0;
          const nav=navigator;
          const hidden=nav.noSuchMember;
          const ok=nav.javaEnabled();
          let threw=false;
          try { (function(){ "use strict"; nav.userAgent = 4; })(); }
          catch(e) { threw = e instanceof TypeError; }
          return [traps, hidden === undefined, ok, threw, Error.stackTraceLimit];
        })()""", name="clean.js", to_py=True)
        assert result == [0, True, False, True, 0]
        output = capsys.readouterr().out
        if mode == "debug":
            assert "    at " in output and "[clean.js:" in output
        else:
            assert output == ""


def test_promise_origin_survives_drain_and_rejection_shows_actual_failure(page):
    page.eval("function later(){throw Error('no')}", name="worker.js")
    page.eval("scheduler.postTask(later); scheduler.postTask(()=>17);", name="issue.js")
    issued = read_debug_capture(page)
    calls = [event for event in issued["events"] if event["operation"] == "call"]
    assert len(calls) == 2
    page.run_until_idle()
    report = read_debug_capture(page)
    failed, succeeded = report["async_events"]
    for call, result in zip(calls, (failed, succeeded)):
        assert result["origin_seq"] == call["seq"]
        assert result["location"] == call["location"]
        assert result["location"]["script_name"] == "issue.js"
    assert failed["call_stack"][0]["script_name"] == "worker.js"
    assert failed["call_stack"][0]["function_name"] == "later"
    assert "call_stack" not in succeeded
    lines = format_access_trace(report).splitlines()
    assert lines[0].startswith("[issue.js:1:11] PROMISE #")
    assert lines[1].startswith("    at later (worker.js:")


@pytest.mark.parametrize("register,pump", [
    ("setTimeout(fail,0)", "run_timers"),
    ("queueMicrotask(fail)", "run_jobs"),
    ("requestAnimationFrame(fail)", "run_animation_frame"),
    ("Promise.resolve().then(fail)", "run_jobs"),
])
def test_async_failures_and_callback_access_use_callback_resource(page, register, pump):
    page.eval("function fail(){nav.language; throw Error('failed')}", name="callback.js")
    page.eval(register, name="setup-task.js")
    read_debug_capture(page)
    getattr(page, pump)()
    batch = read_debug_capture(page)
    read, = batch["events"]
    failure, = batch["async_events"]
    assert read["location"]["script_name"] == "callback.js"
    assert failure["location"]["script_name"] == "callback.js"
    assert failure["call_stack"][0]["function_name"] == "fail"
    assert "    at fail (callback.js:" in format_access_trace(batch)
