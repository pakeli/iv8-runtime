"""Native StorageManager shape and preserved Step-5e monitoring contracts."""

from debug_log_capture import begin_debug_capture, read_debug_capture

import json
from pathlib import Path

import pytest

import liv8

v8_linked = getattr(liv8, "_v8_linked", False)
on_only = pytest.mark.skipif(not v8_linked, reason="requires a V8-linked build")

BASE = "https://access-storage-manager.test/"
HTML = "<html><body></body></html>"
FIXTURES = Path(__file__).resolve().parent / "fixtures" / "bom_10"


def _load(page):
    page.load(HTML, BASE)


def _events(page):
    return read_debug_capture(page, clear=False)["events"]


@on_only
def test_storage_manager_reads_and_calls_are_traced():
    with liv8.Page() as page:
        _load(page)
        begin_debug_capture(page)
        page.eval(
            """
            globalThis.estimate = null;
            globalThis.persisted = null;
            globalThis.persist = null;
            navigator.storage.estimate().then(v => { estimate = v; });
            navigator.storage.persisted().then(v => { persisted = v; });
            navigator.storage.persist().then(v => { persist = v; });
            """,
            name="probe.js"
        )
        page.run_jobs()
        assert page.eval("estimate.usage") == 0
        assert page.eval("estimate.quota") == 10737418240
        assert page.eval("persisted") is False
        assert page.eval("persist") is False

        events = _events(page)
        assert [(event["object_type"], event["label"], event["member"],
                 event["operation"]) for event in events] == [
            ("window", "window", "estimate", "get_probe"),
            ("window", "window", "persisted", "get_probe"),
            ("window", "window", "persist", "get_probe"),
            ("window", "window", "navigator", "get"),
            ("navigator", "navigator", "storage", "get"),
            ("storage_manager", "navigator.storage", "estimate", "call"),
            ("window", "window", "navigator", "get"),
            ("navigator", "navigator", "storage", "get"),
            ("storage_manager", "navigator.storage", "persisted", "call"),
            ("window", "window", "navigator", "get"),
            ("navigator", "navigator", "storage", "get"),
            ("storage_manager", "navigator.storage", "persist", "call"),
            ("host_object", "StorageEstimate", "usage", "get"),
            ("host_object", "StorageEstimate", "quota", "get"),
        ]
        assert all(event["source_kind"] == "eval" for event in events)
        assert all(event["resource_name"] == "probe.js" for event in events[:-2])
        assert all(event["resource_name"] == "<eval>" for event in events[-2:])
        assert len({event["object_id"] for event in events
                    if event["object_type"] == "storage_manager"}) == 1


@on_only
def test_storage_manager_native_shape_identity_and_writable_methods():
    with liv8.Page() as page:
        _load(page)
        reference = json.loads((FIXTURES / "storage-secure.json").read_text())["result"]
        assert page.eval("navigator.storage === navigator.storage") is True
        assert page.eval(
            "navigator.storage.estimate === navigator.storage.estimate"
        ) is True
        assert page.eval(
            "Object.getPrototypeOf(navigator.storage) === StorageManager.prototype"
        ) is True
        assert page.eval("Reflect.ownKeys(navigator.storage)", to_py=True) == reference["storage"]["ownKeys"]
        assert page.eval("Object.prototype.toString.call(navigator.storage)") == reference["storage"]["tag"]
        assert page.eval("Reflect.ownKeys(StorageManager.prototype).map(String)", to_py=True) == reference["interfaces"]["StorageManager"]["prototype"]["keys"]
        for member in ("estimate", "persisted", "persist", "getDirectory"):
            descriptor = page.eval("""(() => {
              const d = Object.getOwnPropertyDescriptor(StorageManager.prototype,
                """ + json.dumps(member) + """);
              return {kind: 'value' in d ? 'data' : 'accessor', writable: d.writable,
                enumerable: d.enumerable, configurable: d.configurable};
            })()""", to_py=True)
            expected = reference["interfaces"]["StorageManager"]["prototype"]["members"][member]
            assert descriptor == {key: expected[key] for key in descriptor}

        for tracing in (False, True):
            if tracing:
                begin_debug_capture(page)
            assert page.eval("""(() => {
              const manager = navigator.storage;
              const original = manager.estimate;
              manager.estimate = 1;
              const shadow = manager.estimate === 1 &&
                Object.hasOwn(manager, 'estimate') && StorageManager.prototype.estimate === original;
              delete manager.estimate;
              navigator.storage = null;
              let strictRejected = false;
              try { (function () { 'use strict'; navigator.storage = null; })(); }
              catch (error) { strictRejected = error instanceof TypeError; }
              return shadow && strictRejected && navigator.storage === manager &&
                manager.estimate === original && !Object.hasOwn(manager, 'estimate');
            })()""") is True


@on_only
def test_storage_manager_descriptor_does_not_evaluate_the_parent_getter():
    with liv8.Page() as page:
        _load(page)
        begin_debug_capture(page)
        descriptor = page.eval(
            """
            (() => {
              const own = Object.getOwnPropertyDescriptor(navigator, 'storage');
              const d = Object.getOwnPropertyDescriptor(Navigator.prototype, 'storage');
              return [own === undefined, typeof d.get, d.enumerable,
                      d.configurable,
                      d.get.call(navigator) === navigator.storage].join('|');
            })();
            """,
            name="probe.js"
        )
        assert descriptor == "true|function|true|true|true"
        assert [(event["object_type"], event["member"], event["operation"])
                for event in _events(page)] == [
            ("window", "navigator", "get"),
            ("navigator", "storage", "get_own_property_descriptor"),
            ("window", "Navigator", "get"),
            ("host_object", "storage", "get_own_property_descriptor"),
            ("window", "navigator", "get"),
            ("navigator", "storage", "get"),
            ("window", "navigator", "get"),
            ("navigator", "storage", "get")]


@on_only
def test_storage_manager_selection_and_generation():
    with liv8.Page() as page:
        _load(page)
        begin_debug_capture(page, select_types=["storage_manager"])
        page.eval("navigator.storage.estimate();"
                  "navigator.storage.persisted();",
                  name="probe.js")
        events = _events(page)
        assert [(event["object_type"], event["member"], event["operation"]) for event in events] == [
            ("storage_manager", "estimate", "call"),
            ("storage_manager", "persisted", "call"),
        ]
        first_id = events[0]["object_id"]
        assert events[0]["generation"] == 2

        page.load(HTML, BASE)
        page.eval("navigator.storage.persist();", name="probe.js")
        events = [
            event for event in _events(page)
            if event["object_type"] == "storage_manager"
            and event["source_kind"] == "eval"
        ]
        assert [(event["generation"], event["operation"]) for event in events] == [
            (2, "call"), (2, "call"), (3, "call")]
        assert {event["object_id"] for event in events[:2]} == {first_id}
        assert events[2]["object_id"] != first_id
