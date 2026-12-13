"""Debug batches keep complete records within independent native budgets."""

import pytest

import liv8
from liv8._trace_format import format_access_trace


pytestmark = pytest.mark.skipif(not liv8._v8_linked, reason="requires V8")
PAYLOAD_LIMIT = 8 * 1024 * 1024


@pytest.fixture
def capture():
    with liv8.Page(mode="debug") as page:
        batches = []
        page._emit_debug_trace = lambda: batches.append(page._native._drain_debug_log())
        page.eval("const nav = navigator, probe = hostProbe, store = localStorage;")
        yield page, batches
        del page._emit_debug_trace


def test_event_limit_preserves_results_and_resets_after_failure(capsys):
    with liv8.Page(mode="debug") as page:
        page.eval("const nav = navigator")
        capsys.readouterr()
        with pytest.raises(liv8.JSError, match="original failure"):
            page.eval("for (let i=0; i<16401; i++) nav.language; throw Error('original failure')")
        output = capsys.readouterr().out
        assert output.count("GET navigator.language") == 16384
        assert output.endswith(
            "WARNING: 17 trace event(s) dropped (capacity 16384 events, 8388608 metadata bytes).\n"
        )
        page.eval("nav.language")
        output = capsys.readouterr().out
        assert output.count("GET navigator.language") == 1 and "WARNING" not in output


def test_cumulative_arguments_and_returns_keep_only_whole_events(capture):
    page, batches = capture
    assert page.eval("""
        const text = 'a'.repeat(256 * 1024);
        let count = 0;
        for (let i=0; i<20; i++) count += probe.echo(text).length;
        count
    """) == 20 * 256 * 1024
    report = batches[-1]
    assert report["max_payload_bytes"] == PAYLOAD_LIMIT
    assert len(report["events"]) == 15 and report["dropped_events"] == 5
    expected = "string:262144:" + "a" * 262144
    for event in report["events"]:
        assert event["argument_summaries"] == [expected]
        assert event["return_summary"] == expected
    assert page.eval("probe.echo('oversize')") == "oversize"
    assert batches[-1]["events"][0]["return_summary"] == "string:8:oversize"
    assert batches[-1]["dropped_events"] == 0


@pytest.mark.parametrize(("expression", "expected"), [
    ("probe.echo('界'.repeat(3 * 1024 * 1024)).length", 3 * 1024 * 1024),
    (r"probe.echo('\x01'.repeat(3 * 1024 * 1024)).length", 3 * 1024 * 1024),
    ("probe.echo(Promise.resolve(1), ...extras) instanceof Promise", True),
    ("Object.prototype.toString.call({}, ...extras)", "[object Object]"),
    ("matchMedia('all', ...extras).matches", True),
])
def test_large_values_and_bridge_arguments_do_not_leak_partial_calls(capture, expression, expected):
    page, batches = capture
    page.eval("const extras = Array(10).fill('x'.repeat(1024 * 1024))")
    assert page.eval(expression) == expected
    report = batches[-1]
    assert report["dropped_events"] > 0
    assert all(event["operation"] != "call" for event in report["events"])
    assert report["async_events"] == []
    page.eval("nav.language")
    assert [event["member"] for event in batches[-1]["events"]] == ["language"]


def test_oversized_outer_call_preserves_completed_nested_access(capture):
    page, batches = capture
    assert page.eval("""
        store.getItem({toString(){nav.language; return 'key'}}, 'x'.repeat(9 * 1024 * 1024))
    """) is None
    report = batches[-1]
    assert report["dropped_events"] == 1
    assert [(event["member"], event["operation"]) for event in report["events"]] == [
        ("getItem", "get"), ("language", "get"),
    ]


def test_promise_results_have_a_separate_cumulative_budget(capture):
    page, batches = capture
    page.eval("""
        const text = 'a'.repeat(1024 * 1024);
        for (let i=0; i<10; i++) probe.echo(Promise.resolve(text));
        nav.language
    """)
    report = batches[-1]
    assert len(report["events"]) == 11 and report["dropped_events"] == 0
    assert len(report["async_events"]) == 7 and report["dropped_async_events"] == 3
    assert all(event["value_summary"].startswith("string:1048576:")
               for event in report["async_events"])
    page.eval("probe.echo(Promise.resolve(17))")
    assert batches[-1]["async_events"][0]["value_summary"] == "number:17"
    assert batches[-1]["dropped_async_events"] == 0


@pytest.mark.parametrize("expression", [
    "Promise.reject(text)", "probe.echo(Promise.reject(text))", "queueMicrotask(()=>{throw text})",
])
def test_oversized_async_error_is_reported_once(capture, expression):
    page, batches = capture
    page.eval("const text = 'a'.repeat(9 * 1024 * 1024)")
    page.eval(expression)
    if expression.startswith("queueMicrotask"):
        page.run_jobs()
    report = batches[-1]
    assert report["async_events"] == [] and report["dropped_async_events"] == 1
    assert format_access_trace(report).endswith("WARNING: 1 async observation(s) dropped.")
