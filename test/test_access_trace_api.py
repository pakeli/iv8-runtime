"""The retired manual trace family must not leak back into the public API."""

import inspect

import pytest

import liv8


REMOVED = ("start_access_trace", "stop_access_trace", "read_access_trace", "access_trace_report")


@pytest.mark.parametrize("name", REMOVED)
def test_manual_trace_family_is_absent_in_both_build_modes(name):
    assert not hasattr(liv8.Page, name)
    assert not hasattr(liv8, name)
    native = getattr(liv8._core, "Page", None)
    if native is not None:
        assert not hasattr(native, name)


def test_constructor_mode_is_keyword_only_and_defaults_to_prod():
    parameters = inspect.signature(liv8.Page).parameters
    assert list(parameters) == ["environment", "mode"]
    assert parameters["mode"].kind == inspect.Parameter.KEYWORD_ONLY
    assert parameters["mode"].default == "prod"


def test_load_exposes_no_mode_or_manual_trace_options():
    parameters = inspect.signature(liv8.Page.load).parameters
    assert list(parameters) == ["self", "html", "base_url", "scripts", "resources"]


@pytest.mark.parametrize("linked", [False, True], ids=["v8-free", "linked"])
@pytest.mark.parametrize("mode,error_type", [
    (None, TypeError), (False, TypeError), (0, TypeError), ([], TypeError),
    ({}, TypeError), (b"debug", TypeError), (object(), TypeError),
    ("", ValueError), ("Debug", ValueError), ("production", ValueError), ("off", ValueError),
])
def test_constructor_validates_mode_before_native_allocation_and_v8_check(
        monkeypatch, linked, mode, error_type):
    native_allocations = []

    def unexpected_native_allocation(*arguments):
        native_allocations.append(arguments)
        raise AssertionError("invalid mode must not allocate a native Page")

    monkeypatch.setattr(liv8._core, "_v8_linked", linked)
    monkeypatch.setattr(liv8._core, "Page", unexpected_native_allocation, raising=False)
    with pytest.raises(error_type, match="mode"):
        liv8.Page(mode=mode)
    assert native_allocations == []


def test_constructor_rejects_positional_mode_before_native_allocation(monkeypatch):
    native_allocations = []

    def unexpected_native_allocation(*arguments):
        native_allocations.append(arguments)
        raise AssertionError("positional mode must not allocate a native Page")

    monkeypatch.setattr(liv8._core, "Page", unexpected_native_allocation, raising=False)
    with pytest.raises(TypeError):
        liv8.Page(None, "debug")
    assert native_allocations == []


@pytest.mark.parametrize("options", [{}, {"mode": "debug"}, {"mode": "prod"}])
def test_valid_constructor_modes_keep_the_v8_free_unavailable_guard(monkeypatch, options):
    monkeypatch.setattr(liv8._core, "_v8_linked", False)
    with pytest.raises(RuntimeError, match="does not link V8"):
        liv8.Page(**options)


@pytest.mark.parametrize("failure_type", [RuntimeError, KeyboardInterrupt, SystemExit])
@pytest.mark.parametrize("cleanup_failure_type", [None, RuntimeError, SystemExit],
                         ids=["cleanup-succeeds", "cleanup-error", "cleanup-exit"])
def test_failed_debug_constructor_disposes_native_page_and_preserves_original_error(
        monkeypatch, failure_type, cleanup_failure_type):
    failure = failure_type("debug initialization failed")
    cleanup_failure = (None if cleanup_failure_type is None
                       else cleanup_failure_type("cleanup failed"))
    operations = []

    class FailingNativePage:
        def _set_debug_logging(self, enabled):
            operations.append(("enable", enabled))
            raise failure

        def dispose(self):
            operations.append(("dispose",))
            if cleanup_failure is not None:
                raise cleanup_failure

    def allocate_native_page(environment, *, debug_global):
        assert debug_global is True
        operations.append(("allocate",))
        return FailingNativePage()

    monkeypatch.setattr(liv8._core, "_v8_linked", True)
    monkeypatch.setattr(liv8._core, "Page", allocate_native_page, raising=False)
    with pytest.raises(failure_type) as caught:
        liv8.Page(mode="debug")
    assert caught.value is failure
    assert operations == [("allocate",), ("enable", True), ("dispose",)]


@pytest.mark.skipif(not liv8._v8_linked, reason="requires V8")
def test_mode_logs_api_access_values_without_any_manual_control(capsys):
    with liv8.Page(mode="debug") as page:
        page.load("<html></html>", "https://mode.test/")
        assert page.eval("navigator.missingModeTestProperty === undefined") is True
        assert "GET navigator.missingModeTestProperty -> undefined" in capsys.readouterr().out
        assert page.eval("navigator.language") == "en-US"
        assert 'GET navigator.language -> "en-US"' in capsys.readouterr().out
        assert page.eval("typeof document.querySelector") == "function"
        assert "METHOD document.querySelector -> <Function>" in capsys.readouterr().out
        for name in REMOVED:
            assert page.eval("typeof globalThis[" + repr(name) + "]") == "undefined"
