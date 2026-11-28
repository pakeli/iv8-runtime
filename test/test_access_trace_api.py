"""The retired manual trace family must not leak back into the public API."""

import inspect

import pytest

import iv8


REMOVED = ("start_access_trace", "stop_access_trace", "read_access_trace", "access_trace_report")


@pytest.mark.parametrize("name", REMOVED)
def test_manual_trace_family_is_absent_in_both_build_modes(name):
    assert not hasattr(iv8.Page, name)
    assert not hasattr(iv8, name)
    native = getattr(iv8._core, "Page", None)
    if native is not None:
        assert not hasattr(native, name)


def test_load_mode_remains_keyword_only_and_has_no_manual_trace_options():
    parameters = inspect.signature(iv8.Page.load).parameters
    assert parameters["mode"].kind == inspect.Parameter.KEYWORD_ONLY
    assert parameters["mode"].default is None
    assert "max_events" not in parameters
    assert "object_types" not in parameters


@pytest.mark.skipif(not iv8._v8_linked, reason="requires V8")
def test_mode_logs_missing_access_without_any_manual_control(capsys):
    with iv8.Page() as page:
        page.load("<html></html>", "https://mode.test/", mode="debug")
        page.eval("navigator.missingModeTestProperty")
        assert "GET navigator.missingModeTestProperty -> <missing>" in capsys.readouterr().out
        for name in REMOVED:
            assert page.eval("typeof globalThis[" + repr(name) + "]") == "undefined"
