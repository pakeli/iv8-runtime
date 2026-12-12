"""Readable access logs: pure metadata formatting plus real-V8 integration."""

from debug_log_capture import begin_debug_capture, read_debug_capture

import copy
import json

import pytest

import liv8
from liv8._trace_format import format_access_trace


on_only = pytest.mark.skipif(not liv8._v8_linked, reason="requires a V8-linked build")


def _event(**changes):
    event = {
        "seq": 1, "generation": 1, "object_id": 1,
        "object_type": "document", "label": "document", "member": "cookie",
        "operation": "get", "phase": "enter", "resource_name": "<eval>",
        "source_kind": "eval", "outcome": "returned", "value_summary": "string:0:",
    }
    event.update(changes)
    return event


def _report(*events, dropped=0):
    return {
        "events": list(events), "enabled": True, "generation": 1,
        "max_events": 10, "dropped_events": dropped,
        "coverage": {"not_covered": ["in"]},
    }


def test_well_known_symbol_member_is_distinct_from_identically_named_strings():
    symbol = _event(label="HTMLDocument.prototype", member="Symbol.toStringTag",
                    member_kind="symbol", value_summary="string:12:HTMLDocument")
    assert format_access_trace(_report(symbol)) == 'GET HTMLDocument.prototype[Symbol.toStringTag] -> "HTMLDocument"'
    string = dict(symbol)
    del string["member_kind"]
    assert format_access_trace(_report(string)) == 'GET HTMLDocument.prototype["Symbol.toStringTag"] -> "HTMLDocument"'
    string["member"] = "[Symbol.toStringTag]"
    assert format_access_trace(_report(string)) == 'GET HTMLDocument.prototype["[Symbol.toStringTag]"] -> "HTMLDocument"'


def test_unknown_symbol_member_text_is_not_interpreted_as_source():
    event = _event(member='Symbol.toStringTag]\\nforged', member_kind="symbol")
    rendered = format_access_trace(_report(event))
    assert rendered.startswith('GET document["')
    assert len(rendered.splitlines()) == 1


@pytest.mark.parametrize("summary,expected", [
    ("string:0:", '""'),
    ("string:3:a:b", '"a:b"'),
    ("string:3:值", '"值"'),
    (r"string:1:\n", r'"\n"'),
    (r"string:2:\\n", r'"\\n"'),
    (r"string:3:\x00hi", r'"\u0000hi"'),
    (r"string:1:\x7f", r'"\u007f"'),
    ('string:1:"', r'"\""'),
    ("number:0", "0"), ("number:-0", "-0"), ("number:2.5", "2.5"),
    ("number:nan", "NaN"), ("number:inf", "Infinity"),
    ("number:-inf", "-Infinity"),
    ("boolean:true", "true"), ("boolean:false", "false"),
    ("null", "null"), ("undefined", "undefined"),
    ("array", "<Array>"), ("object", "<Object>"),
    ("function", "<Function>"), ("host_object", "<HostObject>"),
    ("bigint", "<BigInt>"), ("symbol", "<Symbol>"),
])
def test_values_are_readable_and_distinct(summary, expected):
    assert format_access_trace(_report(_event(value_summary=summary))) == \
        "GET document.cookie -> " + expected


def test_original_user_event_and_report_are_not_modified():
    report = _report(_event())
    before = copy.deepcopy(report)
    assert format_access_trace(report) == 'GET document.cookie -> ""'
    assert report == before


def test_64_byte_real_ellipsis_and_67_byte_truncation_are_distinct():
    real = "a" * 61 + "..."
    truncated = "a" * 64 + "..."
    assert format_access_trace(_report(_event(value_summary="string:64:" + real))) == \
        'GET document.cookie -> "' + real + '"'
    assert format_access_trace(_report(_event(value_summary="string:67:" + truncated))) == \
        'GET document.cookie -> "' + "a" * 64 + '" … <truncated, 67 bytes>'


def test_full_capture_marker_disambiguates_an_identical_legacy_ellipsis_summary():
    complete = "a" * 64 + "..."
    event = _event(value_summary="string:67:" + complete)
    legacy = _report(event)
    full = copy.deepcopy(legacy)
    full["coverage"]["string_capture"] = "full"
    assert format_access_trace(legacy) == 'GET document.cookie -> "' + "a" * 64 + '" … <truncated, 67 bytes>'
    assert format_access_trace(full) == "GET document.cookie -> " + json.dumps(complete)


def test_multibyte_truncation_and_omitted_preview_are_explicit():
    assert format_access_trace(_report(_event(value_summary="string:67:" + "值" * 21 + "..."))) == \
        'GET document.cookie -> "' + "值" * 21 + '" … <truncated, 67 bytes>'
    assert format_access_trace(_report(_event(value_summary="string:5000:..."))) == \
        "GET document.cookie -> <String: 5000 bytes; preview not recorded>"


@pytest.mark.parametrize("summary", ["string:bad:x", "string:3", "string:-1:x", "string:8:...", "future:type"])
def test_unrecognized_or_incomplete_summaries_are_not_invented(summary):
    assert "<summary: " in format_access_trace(_report(_event(value_summary=summary)))


def test_paths_controls_and_values_stay_on_one_line():
    text = format_access_trace(_report(_event(
        label="document\nforged", member='a.b"\n',
        value_summary="string:3:\u2028")))
    assert text == r'GET document\nforged["a.b\"\n"] -> "\u2028"'
    assert len(text.splitlines()) == 1
    for character in ("\x85", "\u2028", "\u2029"):
        value = character.encode("utf-8")
        output = format_access_trace(_report(_event(value_summary=f"string:{len(value)}:" + character)))
        assert len(output.splitlines()) == 1


def test_call_arguments_and_legacy_missing_argument_marker_remain_compatible():
    event = _event(operation="call", label="hostProbe", member="add",
                   argument_count=2, argument_summaries=["number:2", "number:3"],
                   return_summary="number:5")
    assert format_access_trace(_report(event)) == "CALL hostProbe.add(2, 3) -> 5"
    event.update(argument_count=10, argument_summaries=["null"] * 8)
    assert "… <2 more arguments>" in format_access_trace(_report(event))
    event.update(argument_count=12, argument_summaries=["number:" + str(index) for index in range(12)])
    full = _report(event)
    full["coverage"]["string_capture"] = "full"
    assert format_access_trace(full) == "CALL hostProbe.add(" + ", ".join(map(str, range(12))) + ") -> 5"
    event.update(argument_count=0, argument_summaries=[])
    assert "hostProbe.add()" in format_access_trace(_report(event))


def test_absent_values_and_returns_are_not_undefined():
    event = _event()
    del event["value_summary"]
    assert format_access_trace(_report(event)) == "GET document.cookie -> <value not recorded>"
    event.update(operation="call")
    assert format_access_trace(_report(event)) == \
        "CALL document.cookie(<arguments not recorded>) -> <return value not recorded>"


def test_setter_is_an_assignment_and_incomplete_attempt_is_marked():
    event = _event(operation="set", value_summary="string:3:a=1")
    assert format_access_trace(_report(event)) == 'SET document.cookie = "a=1"'
    del event["outcome"]
    assert format_access_trace(_report(event)).endswith(" [completion not recorded]")


def test_throwing_operations_show_exception_without_duplicate_prefix_or_newline():
    event = _event(operation="set", value_summary="object", outcome="threw",
                   exception_name="TypeError", exception_message="Uncaught TypeError: bad\nvalue")
    assert format_access_trace(_report(event)) == \
        r"SET document.cookie = <Object> !! TypeError: bad\nvalue"


@pytest.mark.parametrize("operation,expected", [
    ("has", "HAS document.cookie -> true"),
    ("get_own_property_descriptor", "DESCRIBE document.cookie -> true"),
    ("delete", "DELETE document.cookie -> true"),
    ("own_keys", "KEYS document -> true"),
    ("define_property", "DEFINE document.cookie"),
    ("get_method", "METHOD document.cookie -> <Function>"),
])
def test_other_operations_remain_identifiable(operation, expected):
    assert format_access_trace(_report(_event(operation=operation, return_summary="boolean:true"))) == expected


def test_missing_probe_and_captured_undefined_show_the_same_js_value():
    event = _event(operation="get_probe", resolution="missing")
    assert format_access_trace(_report(event)) == "GET document.cookie -> undefined"
    assert format_access_trace(_report(_event(value_summary="undefined"))) == \
        "GET document.cookie -> undefined"


@pytest.mark.parametrize("resolution", [None, "", "unknown"])
def test_unresolved_probe_does_not_invent_an_undefined_value(resolution):
    event = _event(operation="get_probe")
    del event["value_summary"]
    if resolution is not None:
        event["resolution"] = resolution
    assert format_access_trace(_report(event)) == \
        "GET document.cookie -> <value not recorded>"


def test_empty_trace_and_batch_warning():
    assert format_access_trace(_report()) == ""
    assert format_access_trace(_report(dropped=3)) == \
        "WARNING: 3 trace event(s) dropped (capacity 10)."


def _receiver_call(**changes):
    event = _event(operation="call", label="Object.prototype", member="toString",
                   argument_count=0, argument_summaries=[],
                   return_summary="string:15:[object Object]")
    event.update(changes)
    return event


@pytest.mark.parametrize("summary,expected", [
    ("null", "null"), ("undefined", "undefined"),
    ("string:0:", '""'), ("string:3:a:b", '"a:b"'),
    (r"string:1:\n", r'"\n"'), ("number:-0", "-0"),
    ("boolean:false", "false"), ("object", "<Object>"),
    ("array", "<Array>"), ("function", "<Function>"),
    ("host_object", "<HostObject>"), ("bigint", "<BigInt>"),
    ("symbol", "<Symbol>"), (None, "<receiver not recorded>"),
])
def test_call_receiver_uses_captured_summary_without_inventing_extra_arguments(summary, expected):
    event = _receiver_call(receiver_summary=summary)
    assert format_access_trace(_report(event)) == (
        "CALL Object.prototype.toString.call(" + expected + ') -> "[object Object]"')


def test_named_native_host_receiver_and_extra_arguments_remain_distinct():
    event = _receiver_call(receiver_summary="host_object", receiver_label="document",
                           argument_count=2, argument_summaries=["number:7", "string:1:x"],
                           return_summary="string:21:[object HTMLDocument]")
    assert format_access_trace(_report(event)) == (
        'CALL Object.prototype.toString.call(<HostObject: document>, 7, "x") -> "[object HTMLDocument]"')


@pytest.mark.parametrize("label,expected", [
    ("document", "<HostObject: document>"),
    ("native_label$1", "<HostObject: native_label$1>"),
    ("document node", '<HostObject: "document node">'),
    ("document, null", '<HostObject: "document, null">'),
    ("document>", '<HostObject: "document>">'),
    ('document"), null', r'<HostObject: "document\"), null">'),
    ("document\nforged", r'<HostObject: "document\nforged">'),
    ("文档", '<HostObject: "文档">'),
    ("document\u2028forged", r'<HostObject: "document\u2028forged">'),
])
def test_native_receiver_labels_are_quoted_and_cannot_add_log_lines_or_arguments(label, expected):
    event = _receiver_call(receiver_summary="host_object", receiver_label=label)
    text = format_access_trace(_report(event))
    assert text == 'CALL Object.prototype.toString.call(' + expected + ') -> "[object Object]"'
    assert len(text.splitlines()) == 1


@pytest.mark.parametrize("summary,expected", [
    ("object", "<Object>"), ("array", "<Array>"),
    ("function", "<Function>"), ("null", "null"),
])
def test_receiver_label_does_not_name_an_arbitrary_non_host_value(summary, expected):
    event = _receiver_call(receiver_summary=summary, receiver_label="document>, null")
    assert format_access_trace(_report(event)) == (
        "CALL Object.prototype.toString.call(" + expected + ') -> "[object Object]"')


@pytest.mark.parametrize("label", ["", None])
def test_empty_native_receiver_label_keeps_the_type_only_placeholder(label):
    event = _receiver_call(receiver_summary="host_object", receiver_label=label)
    assert format_access_trace(_report(event)) == (
        'CALL Object.prototype.toString.call(<HostObject>) -> "[object Object]"')


def test_receiver_label_without_receiver_summary_keeps_the_legacy_call_form():
    event = _receiver_call(receiver_label="document")
    assert format_access_trace(_report(event)) == 'CALL Object.prototype.toString() -> "[object Object]"'


@pytest.mark.parametrize("argument_count", [None, 0, 3])
def test_receiver_does_not_hide_missing_argument_or_return_metadata(argument_count):
    event = _receiver_call(receiver_summary="undefined")
    del event["argument_summaries"]
    del event["return_summary"]
    if argument_count is None:
        del event["argument_count"]
    else:
        event["argument_count"] = argument_count
    assert format_access_trace(_report(event)) == (
        "CALL Object.prototype.toString.call(undefined, <arguments not recorded>) -> <return value not recorded>")


def test_receiver_is_not_counted_as_a_legacy_omitted_extra_argument():
    event = _receiver_call(receiver_summary="object", argument_count=10,
                           argument_summaries=["number:" + str(index) for index in range(8)])
    expected_arguments = ", ".join(map(str, range(8))) + ", … <2 more arguments>"
    assert format_access_trace(_report(event)) == (
        "CALL Object.prototype.toString.call(<Object>, " + expected_arguments + ') -> "[object Object]"')


def test_throwing_call_keeps_the_receiver_and_escapes_the_exception_message():
    event = _receiver_call(receiver_summary="null", outcome="threw",
                           argument_count=1, argument_summaries=["string:1:x"],
                           exception_name="TypeError",
                           exception_message="Uncaught TypeError: bad\nreceiver")
    del event["return_summary"]
    text = format_access_trace(_report(event))
    assert text == r'CALL Object.prototype.toString.call(null, "x") !! TypeError: bad\nreceiver'
    assert len(text.splitlines()) == 1


def test_receiver_strings_respect_full_capture_and_saved_legacy_encoding():
    value = "a" * 64 + "..."
    event = _receiver_call(receiver_summary="string:67:" + value)
    legacy = _report(event)
    full = copy.deepcopy(legacy)
    full["coverage"]["string_capture"] = "full"
    assert format_access_trace(legacy) == (
        'CALL Object.prototype.toString.call("' + "a" * 64 +
        '" … <truncated, 67 bytes>) -> "[object Object]"')
    assert format_access_trace(full) == (
        "CALL Object.prototype.toString.call(" + json.dumps(value) + ') -> "[object Object]"')


def test_receiver_rendering_does_not_modify_the_captured_event_or_report():
    report = _report(_receiver_call(receiver_summary="host_object", receiver_label="document node",
                                    argument_count=1, argument_summaries=["string:1:x"]))
    report["coverage"]["string_capture"] = "full"
    before = copy.deepcopy(report)
    assert format_access_trace(report) == (
        'CALL Object.prototype.toString.call(<HostObject: "document node">, "x") -> "[object Object]"')
    assert report == before


@on_only
def test_native_cookie_user_workflow_and_raw_compatibility():
    with liv8.Page() as page:
        begin_debug_capture(page)
        page.eval("document.cookie; document.cookie = 'a=1'; document.cookie")
        expected = '\n'.join([
            '[<eval>:1:1] GET window.document -> <HTMLDocument>',
            '[<eval>:1:10] GET document.cookie -> ""',
            '[<eval>:1:18] GET window.document -> <HTMLDocument>',
            '[<eval>:1:34] SET document.cookie = "a=1"',
            '[<eval>:1:43] GET window.document -> <HTMLDocument>',
            '[<eval>:1:52] GET document.cookie -> "a=1"',
        ])
        assert read_debug_capture(page, clear=False, format="text") == expected
        assert len(read_debug_capture(page, clear=False)["events"]) == 6
        raw = read_debug_capture(page, clear=False)
        assert raw["events"][0]["value_summary"] == "host_object"
        assert raw["events"][1]["value_summary"] == "string:0:"
        assert read_debug_capture(page, format="text") == expected
        assert read_debug_capture(page)["events"] == []


@on_only
def test_native_calls_missing_and_method_reference():
    with liv8.Page() as page:
        begin_debug_capture(page)
        page.eval("hostProbe.add(2, 3); hostProbe.echo(null); document.notThere; hostProbe.echo;")
        assert read_debug_capture(page, format="text").splitlines() == [
            "[<eval>:1:11] CALL hostProbe.add(2, 3) -> 5", "[<eval>:1:32] CALL hostProbe.echo(null) -> null",
            "[<eval>:1:44] GET window.document -> <HTMLDocument>",
            "[<eval>:1:53] GET document.notThere -> undefined",
            "    at <anonymous> (<eval>:1:53)",
            "[<eval>:1:73] METHOD hostProbe.echo -> <Function>",
        ]


@on_only
def test_native_complete_strings_unicode_escapes_and_real_ellipsis():
    with liv8.Page() as page:
        begin_debug_capture(page)
        values = ["a" * 67, "a" * 64 + "...", "值" * 21 + "😀", "x" * 5000,
                  ("汉🙂\n\t\\\0" * 600) + "..."]
        page.eval(json.dumps(values) + ".forEach(value=>hostProbe.echo(value))")
        assert read_debug_capture(page, clear=False)["coverage"]["string_capture"] == "full"
        lines = read_debug_capture(page, format="text").splitlines()
        assert len(lines) == len(values)
        for line, value in zip(lines, values):
            prefix = line.partition("] ")[0]
            assert prefix.startswith("[<eval>:1:")
            start = prefix + "] CALL hostProbe.echo("
            assert line.startswith(start)
            argument, returned = line[len(start):].split(") -> ", 1)
            assert json.loads(argument) == json.loads(returned) == value
            assert "<truncated" not in line and "preview not recorded" not in line


@on_only
def test_native_throw_is_readable_and_formatting_does_not_execute_getters():
    with liv8.Page() as page:
        page.eval("globalThis.reads = 0; globalThis.payload = {get danger() { reads++; return 1; }}")
        begin_debug_capture(page)
        page.eval("hostProbe.echo(payload)")
        assert read_debug_capture(page, clear=False, format="text") == \
            "[<eval>:1:11] CALL hostProbe.echo(<Object>) -> <Object>"
        assert page.eval("reads") == 0
        begin_debug_capture(page)
        with pytest.raises(liv8.JSError):
            page.eval("hostProbe.add({valueOf() {throw new RangeError('log\\nboom')}}, 2)")
        output = read_debug_capture(page, format="text")
        assert "CALL hostProbe.add(<Object>, 2) !! RangeError:" in output
        assert "log\\nboom" in output
        assert output.splitlines()[1:] == ["    at <anonymous> (<eval>:1:11)"]


@on_only
def test_native_batch_and_dispose():
    page = liv8.Page()
    try:
        begin_debug_capture(page)
        page.eval("document.cookie; document.cookie;")
        assert read_debug_capture(page, format="text").splitlines() == [
            '[<eval>:1:1] GET window.document -> <HTMLDocument>',
            '[<eval>:1:10] GET document.cookie -> ""',
            '[<eval>:1:18] GET window.document -> <HTMLDocument>',
            '[<eval>:1:27] GET document.cookie -> ""',
        ]
    finally:
        page.dispose()
    with pytest.raises(liv8.JSContextDisposedError):
        read_debug_capture(page, format="text")
