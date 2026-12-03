"""Installed liv8 package identity and native lazy-import regressions."""

from importlib import metadata
from pathlib import Path
import subprocess
import sys
import textwrap
import tomllib

import pytest

import liv8
from liv8 import _core


def test_distribution_metadata_matches_project_version():
    project_file = Path(__file__).resolve().parents[1] / "pyproject.toml"
    project = tomllib.loads(project_file.read_text(encoding="utf-8"))["project"]
    distribution = metadata.distribution("liv8")

    assert project["name"] == distribution.metadata["Name"] == "liv8"
    assert liv8.__version__ == distribution.version == project["version"]


def test_native_extension_and_public_classes_belong_to_liv8():
    assert _core.__name__ == "liv8._core"
    assert Path(_core.__file__).parent == Path(liv8.__file__).parent
    assert liv8.JSContext.__module__ == "liv8.context"
    assert liv8.Page.__module__ == "liv8.page"
    assert liv8.JSError.__module__ == "liv8.errors"
    if liv8._v8_linked:
        assert liv8.JSValue.__module__ == "liv8._core"


@pytest.mark.skipif(not liv8._v8_linked, reason="requires a V8-linked build")
def test_native_paths_work_when_old_package_import_is_blocked():
    # A stale iv8 installation must not hide hard-coded native imports left
    # behind by the rename. A fresh process also covers initial import order.
    script = textwrap.dedent("""\
        import importlib.abc
        import sys

        class BlockOldPackage(importlib.abc.MetaPathFinder):
            def find_spec(self, fullname, path=None, target=None):
                if fullname == "iv8" or fullname.startswith("iv8."):
                    raise AssertionError("legacy package import: " + fullname)

        sys.meta_path.insert(0, BlockOldPackage())

        import liv8

        with liv8.JSContext() as context:
            assert context.eval("undefined") is liv8.JSUndefined
            assert context.eval("[undefined]", to_py=True) == [liv8.JSUndefined]
            value = context.eval("({value: undefined})")
            assert isinstance(value, liv8.JSValue)
            assert value.to_py() == {"value": liv8.JSUndefined}
            try:
                context.eval("throw new TypeError('renamed')", name="rename.js")
            except liv8.JSError as error:
                assert error.name == "TypeError"
                assert error.message == "renamed"
                assert error.resource_name == "rename.js"
            else:
                raise AssertionError("missing JSError")
            try:
                context.eval("Symbol('unsupported')", to_py=True)
            except liv8.JSConversionError:
                pass
            else:
                raise AssertionError("missing JSConversionError")

        try:
            value.to_py()
        except liv8.JSContextDisposedError:
            pass
        else:
            raise AssertionError("missing JSContextDisposedError")

        with liv8.Page() as page:
            page.load("<html><body>renamed</body></html>", "https://example.test/")
            assert page.eval("document.body.textContent") == "renamed"
            assert page.eval("undefined") is liv8.JSUndefined

        assert not any(name == "iv8" or name.startswith("iv8.")
                       for name in sys.modules)
        """)
    result = subprocess.run(
        [sys.executable, "-I", "-c", script],
        capture_output=True,
        text=True,
        timeout=30,
    )
    assert result.returncode == 0, result.stdout + result.stderr
