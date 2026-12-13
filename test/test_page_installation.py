"""Installation and user-script errors have distinct lifecycle boundaries."""

import pytest

import liv8


pytestmark = pytest.mark.skipif(not liv8._v8_linked, reason="requires V8")


@pytest.mark.parametrize("mode", ["prod", "debug"])
def test_new_generation_reinstalls_dependencies_after_script_failure(mode):
    with liv8.Page(mode=mode) as page:
        old = page.eval("document")
        with pytest.raises(liv8.JSError) as caught:
            page.load("<script>window.beforeError = 42; throw Error('user failure')</script>",
                      "https://setup.test/first")
        assert caught.value.message == "user failure"
        assert not page.disposed
        assert page.eval("beforeError") == 42
        assert page.ready_state == "loading"
        with pytest.raises(liv8.JSContextDisposedError):
            old.to_py()

        for scheme, secure in [("http", False), ("https", True)]:
            page.load('<body><div id="sample" title="ok"></div></body>',
                      f"{scheme}://setup.test/next")
            assert page.ready_state == "complete"
            assert page.eval("""[
                typeof beforeError, isSecureContext, typeof crypto.subtle,
                document.querySelector('#sample').attributes.getNamedItem('title').value,
                history.length, typeof localStorage.getItem, typeof scheduler.postTask,
                typeof postMessage, typeof matchMedia, typeof __iv8MakeMediaQueryList,
                typeof __iv8PostMessageDispatch, typeof __iv8PostMessageRecord
            ]""", to_py=True) == [
                "undefined", secure, "object" if secure else "undefined",
                "ok", 1, "function", "function", "function", "function",
                "undefined", "undefined", "undefined",
            ]


def test_private_debug_setup_reports_missing_required_hook():
    with liv8.Page() as page:
        # Private setup on an existing realm lets the test remove an intrinsic
        # before installation, without an injection switch on the public API.
        page.eval("delete Reflect.deleteProperty")
        with pytest.raises(RuntimeError, match="Could not install debug query hooks"):
            page._native._set_debug_logging(True)
        assert not page._native._drain_debug_log()["enabled"]
        page.load("", "https://setup.test/replacement")
        assert page.eval("typeof Reflect.deleteProperty") == "function"


def test_private_debug_setup_keeps_original_v8_exception():
    with liv8.Page() as page:
        page.eval("""Object.defineProperty(Reflect, 'deleteProperty', {
            get() { throw new RangeError('setup getter'); }
        })""", name="setup-source.js")
        with pytest.raises(liv8.JSError) as caught:
            page._native._set_debug_logging(True)
        assert caught.value.name == "RangeError"
        assert caught.value.message == "setup getter"
        assert "setup-source.js" in caught.value.stack
        assert not page._native._drain_debug_log()["enabled"]
