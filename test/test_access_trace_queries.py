"""Step 6d/6f: explicit has/descriptor queries and Reflect target association."""

from debug_log_capture import begin_debug_capture, read_debug_capture

import pytest

import liv8

v8_linked = getattr(liv8, "_v8_linked", False)
on_only = pytest.mark.skipif(not v8_linked, reason="requires a V8-linked build")

BASE = "https://access-queries.test/"
HTML = "<html><body></body></html>"


def _load(page):
    page.load(HTML, BASE)


def _events(page):
    return read_debug_capture(page, clear=False)["events"]


def _query_events(page):
    return [event for event in _events(page)
            if event["operation"] in ("has", "get_own_property_descriptor")]


@on_only
def test_has_and_descriptor_wrappers_record_host_object_queries():
    with liv8.Page() as page:
        _load(page)
        begin_debug_capture(page)
        result = page.eval(
            """
            (() => {
              const a = Object.prototype.hasOwnProperty.call(
                  navigator, 'userAgent');
              const b = Object.hasOwn(navigator, 'userAgent');
              const c = Reflect.has(navigator, 'userAgent');
              const d = Object.getOwnPropertyDescriptor(
                  navigator, 'userAgent');
              const e = Reflect.getOwnPropertyDescriptor(
                  navigator, 'userAgent');
              return [a, b, c, d === undefined, e === undefined,
                      Object.getOwnPropertyDescriptor(
                          navigator, 'missing') === undefined,
                      Reflect.has(navigator, 'missing')].join('|');
            })();
            """,
            name="queries.js"
        )
        assert result == "false|false|true|true|true|true|false"

        events = _query_events(page)
        assert [(event["member"], event["operation"], event["object_type"])
                for event in events] == [
            ("userAgent", "has", "navigator"),
            ("userAgent", "has", "navigator"),
            ("userAgent", "has", "navigator"),
            ("userAgent", "get_own_property_descriptor", "navigator"),
            ("userAgent", "get_own_property_descriptor", "navigator"),
            ("missing", "get_own_property_descriptor", "navigator"),
            ("missing", "has", "navigator"),
        ]
        assert all(event["resource_name"] == "queries.js" for event in events)
        assert all(event["source_kind"] == "eval" for event in events)
        assert len({event["object_id"] for event in events}) == 1
        assert all(event["outcome"] == "returned" for event in events)
        assert [event["return_summary"] for event in events
                if event["operation"] == "has"] == [
            "boolean:false", "boolean:false", "boolean:true", "boolean:false"]
        assert [event["return_summary"] for event in events
                if event["operation"] == "get_own_property_descriptor"] == [
            "undefined", "undefined", "undefined"]


@on_only
def test_has_and_descriptor_targets_selection_and_same_member_identity():
    with liv8.Page() as page:
        _load(page)
        begin_debug_capture(page)
        page.eval(
            "Object.prototype.hasOwnProperty.call(navigator, 'same');"
            "Object.prototype.hasOwnProperty.call(screen, 'same');"
            "Object.getOwnPropertyDescriptor(navigator, 'same');"
            "Object.getOwnPropertyDescriptor(screen, 'same');",
            name="targets.js"
        )
        events = _query_events(page)
        has = [event for event in events if event["operation"] == "has"]
        descriptors = [event for event in events
                       if event["operation"] == "get_own_property_descriptor"]
        assert [(event["object_type"], event["label"], event["member"])
                for event in has] == [
            ("navigator", "navigator", "same"),
            ("screen", "screen", "same"),
        ]
        assert [(event["object_type"], event["label"], event["member"])
                for event in descriptors] == [
            ("navigator", "navigator", "same"),
            ("screen", "screen", "same"),
        ]
        assert has[0]["object_id"] != has[1]["object_id"]
        assert descriptors[0]["object_id"] != descriptors[1]["object_id"]

        begin_debug_capture(page, select_types=["screen"])
        page.eval(
            "Object.prototype.hasOwnProperty.call(navigator, 'same');"
            "Object.prototype.hasOwnProperty.call(screen, 'same');"
            "Object.getOwnPropertyDescriptor(navigator, 'same');"
            "Object.getOwnPropertyDescriptor(screen, 'same');",
            name="targets.js"
        )
        assert [(event["object_type"], event["member"], event["operation"])
                for event in _query_events(page)] == [
            ("screen", "same", "has"),
            ("screen", "same", "get_own_property_descriptor"),
        ]


@on_only
def test_query_wrappers_preserve_behavior_and_document_blind_spots():
    with liv8.Page() as page:
        _load(page)
        # Cache the original descriptor builtin in prod before private tracing
        # starts: prod aliases are not retroactively wrapped, whereas `in` is
        # observed directly at the native interceptor layer (MON-A1).
        page.eval("globalThis.cachedDesc = Object.getOwnPropertyDescriptor;")
        begin_debug_capture(page)
        page.eval(
            "cachedDesc(navigator, 'userAgent');"
            "'userAgent' in navigator;"
            "'missingInProp' in navigator;",
            name="cached.js"
        )
        assert [(event["operation"], event["member"], event["return_summary"])
                for event in _query_events(page)] == [
            ("has", "userAgent", "boolean:true"),
            ("has", "missingInProp", "boolean:false"),
        ]

        begin_debug_capture(page)
        page.eval(
            "Object.getOwnPropertyDescriptor(navigator, 'userAgent');"
            "navigator.hasOwnProperty('userAgent');",
            name="live.js"
        )
        assert [(event["operation"], event["member"])
                for event in _query_events(page)] == [
            ("get_own_property_descriptor", "userAgent"),
            ("has", "userAgent"),
        ]


@on_only
def test_query_wrappers_skip_plain_object_targets():
    with liv8.Page() as page:
        _load(page)
        begin_debug_capture(page)
        page.eval(
            "Object.getOwnPropertyDescriptor({x: 1}, 'x');"
            "Object.hasOwn({x: 1}, 'x');"
            "Reflect.has({x: 1}, 'x');"
            "Object.prototype.hasOwnProperty.call({x: 1}, 'x');",
            name="plain.js"
        )
        assert _query_events(page) == []


@on_only
def test_query_wrappers_are_reinstalled_after_load():
    with liv8.Page() as page:
        _load(page)
        begin_debug_capture(page)
        page.load(HTML, BASE)
        page.eval(
            "Object.getOwnPropertyDescriptor(navigator, 'userAgent');"
            "Reflect.has(navigator, 'userAgent');",
            name="generation.js"
        )
        events = _query_events(page)
        assert [(event["generation"], event["operation"], event["member"])
                for event in events] == [
            (3, "get_own_property_descriptor", "userAgent"),
            (3, "has", "userAgent"),
        ]
