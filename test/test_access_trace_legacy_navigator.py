"""Step 5h: access trace for legacy navigator plugins/mimeTypes/javaEnabled."""

from debug_log_capture import begin_debug_capture, read_debug_capture

import pytest

import liv8

v8_linked = getattr(liv8, "_v8_linked", False)
on_only = pytest.mark.skipif(not v8_linked, reason="requires a V8-linked build")

BASE = "https://access-legacy-navigator.test/"
HTML = "<html><body></body></html>"


def _load(page):
    page.load(HTML, BASE)


def _events(page):
    return read_debug_capture(page, clear=False)["events"]


@on_only
def test_legacy_navigator_reads_and_java_enabled_call_are_traced():
    with liv8.Page() as page:
        _load(page)
        begin_debug_capture(page)
        assert page.eval(
            """
            [navigator.plugins.length, navigator.mimeTypes.length,
             navigator.javaEnabled()].join('|');
            """,
            name="probe.js"
        ) == "0|0|false"
        events = _events(page)
        assert [(event["object_type"], event["label"], event["member"],
                 event["operation"]) for event in events] == [
            ("window", "window", "navigator", "get"),
            ("navigator", "navigator", "plugins", "get"),
            ("plugin_array", "PluginArray", "length", "get"),
            ("window", "window", "navigator", "get"),
            ("navigator", "navigator", "mimeTypes", "get"),
            ("mime_type_array", "MimeTypeArray", "length", "get"),
            ("window", "window", "navigator", "get"),
            ("navigator", "navigator", "javaEnabled", "call"),
        ]
        assert all(event["source_kind"] == "eval" for event in events)
        assert all(event["resource_name"] == "probe.js" for event in events)
        navigator_ids = {event["object_id"] for event in events
                         if event["object_type"] == "navigator"}
        assert len(navigator_ids) == 1
        # The shared native method dispatches through the actual Navigator host.
        assert events[-1]["object_id"] == events[1]["object_id"]


@on_only
def test_legacy_navigator_keeps_identity_shape_and_read_only_behavior():
    with liv8.Page() as page:
        _load(page)
        assert page.eval("navigator.plugins === navigator.plugins") is True
        assert page.eval("navigator.mimeTypes === navigator.mimeTypes") is True
        assert page.eval(
            "navigator.javaEnabled === navigator.javaEnabled") is True
        assert page.eval(
            """
            [Array.isArray(navigator.plugins),
             Object.isFrozen(navigator.plugins),
             navigator.plugins.length,
             Object.getPrototypeOf(navigator.plugins) === PluginArray.prototype,
             Array.isArray(navigator.mimeTypes),
             Object.isFrozen(navigator.mimeTypes),
             navigator.mimeTypes.length].join('|');
            """
        ) == "false|false|0|true|false|false|0"
        assert page.eval(
            """
            (() => {
              const d = Object.getOwnPropertyDescriptor(
                  Navigator.prototype, 'javaEnabled');
              return [typeof d.value, d.writable, d.enumerable,
                      d.configurable].join('|');
            })();
            """
        ) == "function|true|true|true"
        assert page.eval(
            """
            navigator.plugins = [1];
            navigator.mimeTypes = [1];
            navigator.javaEnabled = () => true;
            [navigator.plugins.length, navigator.mimeTypes.length,
             navigator.javaEnabled()].join(',');
            """
        ) == "0,0,true"

        page.eval("delete navigator.javaEnabled")
        with pytest.raises(liv8.JSError, match="Illegal invocation"):
            page.eval("const detached = navigator.javaEnabled; detached();")
        begin_debug_capture(page)
        assert page.eval(
            "const f = navigator.javaEnabled; f.call(navigator);", name="probe.js"
        ) is False
        assert [(event["member"], event["operation"])
                for event in _events(page)] == [
            ("navigator", "get"),
            ("javaEnabled", "get_method"),
            ("navigator", "get"),
            ("javaEnabled", "call")]


@on_only
def test_legacy_navigator_selection_and_generation():
    with liv8.Page() as page:
        _load(page)
        begin_debug_capture(page, select_types=["window"])
        page.eval("navigator.plugins; navigator.javaEnabled();",
                  name="probe.js")
        assert [(event["object_type"], event["member"], event["operation"])
                for event in _events(page)] == [
            ("window", "navigator", "get"), ("window", "navigator", "get")]

        begin_debug_capture(page, select_types=["navigator"])
        page.eval("navigator.plugins; navigator.javaEnabled();",
                  name="probe.js")
        events = _events(page)
        assert [(event["member"], event["operation"]) for event in events] == [
            ("plugins", "get"),
            ("javaEnabled", "call"),
        ]
        first_plugin_id = events[0]["object_id"]
        first_call_id = events[1]["object_id"]
        assert events[0]["generation"] == 2

        page.load(HTML, BASE)
        page.eval("navigator.plugins; navigator.javaEnabled();",
                  name="probe.js")
        events = [
            event for event in _events(page)
            if event["source_kind"] == "eval"
        ]
        assert [event["generation"] for event in events] == [2, 2, 3, 3]
        assert events[2]["object_id"] != first_plugin_id
        assert events[3]["object_id"] != first_call_id
