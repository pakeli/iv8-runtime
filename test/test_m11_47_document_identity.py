"""M11-47: writable document.title and Document identity aliases."""

from debug_log_capture import begin_debug_capture, read_debug_capture

import pytest

import liv8

v8_linked = getattr(liv8, "_v8_linked", False)
on_only = pytest.mark.skipif(not v8_linked, reason="requires a V8-linked build")

BASE = "https://m11-47.test/path?q=1"
HTML = "<html><head><title>Old</title></head><body></body></html>"


def _load(page, html=HTML, base=BASE):
    page.load(html, base)


@on_only
def test_title_is_writable_and_reflects_into_the_title_element():
    with liv8.Page() as page:
        _load(page)
        assert page.eval("document.title") == "Old"
        assert page.eval(
            """
            (() => {
              document.title = 'New';
              const a = [document.title,
                         document.querySelector('title').textContent].join('|');
              document.title = 42;
              const b = [document.title,
                         document.querySelector('title').textContent].join('|');
              document.title = {toString() { return 'Obj'; }};
              return a + '/' + b + '/' + document.title;
            })();
            """
        ) == "New|New/42|42/Obj"


@on_only
def test_title_without_a_title_element_and_conversion_errors():
    with liv8.Page() as page:
        _load(page, "<html><body></body></html>")
        assert page.eval("document.title") == ""
        assert page.eval(
            """
            document.title = 'x';
            [document.title,
             String(document.querySelector('title'))].join('|');
            """
        ) == "x|null"

    with liv8.Page() as page:
        _load(page)
        with pytest.raises(liv8.JSError):
            page.eval(
                "document.title = {toString() { throw new Error('bad'); }};"
            )
        assert page.eval("document.title") == "Old"


@on_only
def test_title_resets_on_load_and_is_page_isolated():
    with liv8.Page() as page:
        _load(page)
        page.eval("document.title = 'Override'")
        assert page.eval("document.title") == "Override"
        _load(page, HTML)
        assert page.eval("document.title") == "Old"
    with liv8.Page() as other:
        _load(other, "<html><head><title>Other</title></head></html>")
        assert other.eval("document.title") == "Other"


@on_only
def test_url_aliases_are_read_only_and_track_the_generation():
    with liv8.Page() as page:
        _load(page)
        assert page.eval(
            "[document.URL, document.documentURI, document.baseURI].join('|')"
        ) == f"{BASE}|{BASE}|{BASE}"
        for member in ("documentURI", "baseURI"):
            with pytest.raises(liv8.JSError):
                page.eval(f"'use strict'; document.{member} = 'changed';")
            assert page.eval(f"document.{member}") == BASE
        _load(page, HTML, "https://other.test/x")
        assert page.eval(
            "[document.documentURI, document.baseURI].join('|')"
        ) == "https://other.test/x|https://other.test/x"


@on_only
def test_default_view_and_location_identity():
    with liv8.Page() as page:
        _load(page)
        assert page.eval(
            """
            [document.defaultView === window,
             document.defaultView === globalThis,
             document.defaultView.document === document,
             document.location === location,
             document.location === document.location,
             document.location.href === document.URL,
             document.location.pathname].join('|');
            """
        ) == "true|true|true|true|true|true|/path"
        with pytest.raises(liv8.JSError):
            page.eval("'use strict'; document.defaultView = 1;")
        page.eval("document.location = '/next'")
        assert page.eval("document.location === location") is True
        assert page.read_navigation_requests()["requests"][0]["url"] == "https://m11-47.test/next"


@on_only
def test_identity_descriptors_and_access_trace():
    with liv8.Page() as page:
        _load(page)
        assert page.eval(
            """
            (() => {
              document.title = 'T';
              const t = Object.getOwnPropertyDescriptor(Document.prototype, 'title');
              const u = Object.getOwnPropertyDescriptor(Document.prototype, 'documentURI');
              return [t.get.call(document), typeof t.set, t.enumerable, t.configurable,
                      u.get.call(document), typeof u.set, u.enumerable, u.configurable].join('|');
            })();
            """
        ) == f"T|function|true|true|{BASE}|undefined|true|true"

        begin_debug_capture(page)
        page.eval(
            """
            document.title;
            document.title = 'X';
            document.documentURI;
            document.baseURI;
            document.defaultView;
            document.location;
            0;
            """,
            name="identity.js",
        )
        events = read_debug_capture(page)["events"]
        assert [(event["object_type"], event["member"], event["operation"])
                for event in events] == [
            ("window", "document", "get"),
            ("document", "title", "get"),
            ("window", "document", "get"),
            ("document", "title", "set"),
            ("window", "document", "get"),
            ("document", "documentURI", "get"),
            ("window", "document", "get"),
            ("document", "baseURI", "get"),
            ("window", "document", "get"),
            ("document", "defaultView", "get"),
            ("window", "document", "get"),
            ("document", "location", "get"),
        ]
        assert events[1]["value_summary"] == "string:1:T"
        assert events[3]["value_summary"] == "string:1:X"
        assert events[3]["outcome"] == "returned"
        # The Document location getter delegates internally; only an explicit
        # user global read should record the Window location getter itself.
        location = page.eval("location")
        assert isinstance(location, liv8.JSValue) and location.context_alive
        assert [(event["object_type"], event["member"], event["operation"])
                for event in read_debug_capture(page)["events"]] == [("window", "location", "get")]
