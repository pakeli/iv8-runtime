"""Test-only observation of mode's native emission batches.

This is not shipped in liv8 and installs no compatibility methods on Page.
The tests observe the same private drain used by automatic debug output. Some
native binding tests enable that internal mode after arranging receivers so
setup accesses do not obscure the operation under test. Public mode behavior is
covered independently by test_page_monitoring_mode.py.

select_types is solely a test-side assertion selector: all event types are
collected by the runtime. There is no production filter or configurable limit.
"""

from copy import deepcopy
import re
import weakref

from liv8._trace_format import format_access_trace


def operation_lines(text):
    """Validate source prefixes while comparing existing operation payloads."""
    result = []
    for line in text.splitlines():
        if line.startswith("    at "):
            assert result and line.endswith(")"), line
            continue
        match = re.fullmatch(r"\[(?:unknown|[^\]]+:[1-9]\d*:[1-9]\d*)\] (.+)", line)
        assert match, line
        result.append(match.group(1))
    return result


def _capture_emission(page):
    state = page._test_debug_log_capture
    batch = page._native._drain_debug_log()
    state["metadata"] = {key: value for key, value in batch.items()
                         if key not in {"events", "async_events", "dropped_async_events"}}
    state["events"].extend(batch["events"])
    state["async_events"].extend(batch.get("async_events", []))
    state["dropped_async_events"] += batch.get("dropped_async_events", 0)


def begin_debug_capture(page, *, select_types=None):
    """Observe subsequent automatic mode emission batches, excluding setup."""
    with page._execution_scope():
        page._native._set_debug_logging(True)
        page._debug_trace = True
        page._test_debug_log_capture = {
            "metadata": {}, "events": [], "async_events": [], "dropped_async_events": 0,
            "select_types": None if select_types is None else frozenset(select_types),
        }
        page_ref = weakref.ref(page)

        def emit():
            live_page = page_ref()
            if live_page is not None:
                _capture_emission(live_page)

        page._emit_debug_trace = emit


def end_debug_capture(page):
    """Disable the private mode path; already emitted test evidence is retained."""
    with page._execution_scope():
        if hasattr(page, "_test_debug_log_capture"):
            _capture_emission(page)
        page._native._set_debug_logging(False)
        page._debug_trace = False


def read_debug_capture(page, clear=True, *, format="raw"):
    """Inspect test-owned emitted evidence, never a public runtime log API."""
    with page._execution_scope():
        state = getattr(page, "_test_debug_log_capture", None)
        if state is None:
            report = page._native._drain_debug_log()
        else:
            _capture_emission(page)
            report = deepcopy(state["metadata"])
            report["events"] = deepcopy(state["events"])
            report["async_events"] = deepcopy(state["async_events"])
            report["dropped_async_events"] = state["dropped_async_events"]
            selection = state["select_types"]
            if selection is not None:
                report["events"] = [event for event in report["events"]
                                    if event["object_type"] in selection]
            if clear:
                state["events"].clear()
                state["async_events"].clear()
                state["dropped_async_events"] = 0
    return format_access_trace(report) if format == "text" else report
