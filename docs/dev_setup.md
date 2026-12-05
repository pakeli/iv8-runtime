# Development Setup

Current API note (`2026-11-28`): browser API logs are controlled only by
`Page(mode="debug" / "prod")`; `load()` does not accept a mode argument.
Manual trace/read/report and load-mode examples in older
release evidence are historical; see `docs/mode_only_logging.md` and the latest
`docs/current_status.md` before following old resume notes.

Package-name instructions updated: `2026-12-03`

This document is a practical quick-start for resuming development on a new machine.

## 1. Repository Basics

From version `0.0.2`, both the distribution and Python import namespace are
`liv8`. Change existing `import iv8` / `from iv8 import ...` callers accordingly;
the new wheel does not ship an `iv8` compatibility alias. The repository name,
C++ namespace and native include paths remain `iv8-runtime` / `iv8`.

- Python package source lives under `python/liv8/`.
- native headers live under `include/iv8/`.
- native implementation lives under `src/`.
- tests live under `test/`.
- build scripts live under `tools/`.

## 2. Python / Build Baseline

From `pyproject.toml`:

- Python: `>=3.11,<3.15`
- build backend: `scikit-build-core`
- bindings: `pybind11`
- tests: `pytest`

## 3. Useful Local Commands

### Inspect recent status

```powershell
git log --oneline --decorate -n 20
git status --short
```

### Build a wheel locally

```powershell
python -m pip wheel . --no-deps -w dist
```

### Install test dependencies

```powershell
python -m pip install -e .[test]
```

### Run the full test suite

```powershell
python -m pytest test -v
```

### Run a focused test file

```powershell
python -m pytest test/test_watch_object_keys.py -v
```

### Local real-V8 loop (macOS arm64)

Build and validate the Python 3.11 wheel first (user direction, `2026-11-28`).
Use separate environments and build directories for later Python ABI targets.

With the pinned monolith in `data/v8/` (`BUILD_INFO.txt` reports
`PLATFORM=macos-arm64`, `V8_VERSION` matching `cmake/v8_pin.cmake`), CMake links
V8 automatically. A rebuild after editing `src/` takes well under a minute:

```bash
python3.11 -m venv data/local-cp311/venv && . data/local-cp311/venv/bin/activate
python -m pip install "pytest>=7" "scikit-build-core>=0.10,<2" "pybind11>=3.0,<4" cmake ninja
MACOSX_DEPLOYMENT_TARGET=11.0 CMAKE_ARGS="-DCMAKE_OSX_DEPLOYMENT_TARGET=11.0" \
  python -m pip wheel . --no-deps --no-build-isolation -w dist
python -m pip install --force-reinstall --no-deps dist/liv8-*-cp311-*.whl
cd /tmp && python -c "import liv8; assert liv8._v8_linked" && python -m pytest "$OLDPWD/test" -q
```

- Run pytest outside the source tree (as CI does) so the installed wheel, not
  `python/liv8`, is imported.
- `--no-build-isolation` reuses the venv's build tools and the incremental
  `build/<wheel_tag>` tree. It also avoids pip fetching build dependencies
  through a filtering proxy.
- The DevTools/watch tests bind a localhost port. In a sandbox that forbids
  local binding they fail with `PermissionError` (21 tests at `2026-11-08`). That
  is an environment limit, not a regression. The expected full result matches
  CI, e.g. `2090 passed, 2 skipped, 1 xfailed` after the audit regressions at `2026-11-14`.

### Audit a code move (`tools/audit_move.py`)

Pure-move PRs of the `page_state.cpp` split (`docs/page_state_split_plan.md`)
must show **0 definition differences**; paste the output into the PR:

```bash
python3 tools/audit_move.py --base master                # changed C++ files vs working tree
python3 tools/audit_move.py --base master --head HEAD    # committed state only
python3 -m pytest tools/test_audit_move.py test/test_audit_move_regressions.py -q
```

The tool tokenizes both sides, splits namespace-scope entities and compares
token streams, ignoring files, line numbers, comments and layout. Only
definitions (bodies/initializers) are gated, counted as removed + added. New
`#include`s, forward declarations, directives, namespace changes, and an
`inline`/`static` added to a moved *function* are listed for review. Variable
specifiers are never ignored. Class members moved out of a class body (split
stage 3.3) are not decomposed yet; extend the tool before that PR.

Brace- and parenthesis-initialized variables retain their storage specifiers and
initializer tokens. Parenthesized declarations whose type names cannot be
resolved by the tokenizer are conservatively counted as definitions. Adding or
changing an ambiguous forward declaration can therefore require manual review.
Directive normalization preserves string and character literal contents,
including whitespace, raw strings and comment markers inside literals. Spacing
that distinguishes function-like and object-like macros is preserved as well.

## 4. Platform Notes

### Linux

- Linux is the main release/distribution target according to
  `docs/phase9_release_strategy.md`.
- wheel and monolith build helpers exist in:
  - `tools/build_v8_linux.sh`
  - `tools/build_v8_manylinux.sh`
  - `tools/build_linux_wheels.sh`

### Windows

- Windows build helpers exist:
  - `tools/fetch_v8_windows.bat`
  - `tools/build_v8_windows.bat`
- `pyproject.toml` config expects `clang-cl` on Windows.
- Treat Windows as a development/build target, not the primary release baseline,
  unless repository docs are updated.

### macOS

- Apple Silicon (**arm64**) is the supported macOS release target; Intel/x64 and
  universal2 wheels are not built.
- Build the pinned V8 monolith first (requires Xcode Command Line Tools):

  ```bash
  tools/build_v8_macos.sh                 # arm64 on Apple Silicon
  V8_TARGET_CPU=x64 tools/build_v8_macos.sh   # optional Intel build
  ```

- Then build a V8-linked wheel:

  ```bash
  MACOSX_DEPLOYMENT_TARGET=11.0   CMAKE_ARGS="-DCMAKE_OSX_DEPLOYMENT_TARGET=11.0"   python -m pip wheel . --no-deps -w dist
  ```

  The wheel is tagged `macosx_11_0_arm64` on Apple Silicon.
- Release CI: `.github/workflows/release-macos.yml` runs on `macos-15`
  (arm64), builds/caches the V8 monolith, and tests cp311–cp314.
- The general CI macOS lanes are V8-free skeleton shape guards, not release
  lanes.

## 5. CI / Release Entry Points

- general CI: `.github/workflows/ci.yml`
- real-V8 push/PR CI: `.github/workflows/v8-ci.yml` (Linux x64 / Python 3.13;
  latest monitoring run `41848183724`, `1878 passed, 2 skipped`; required merge
  check: `Linux x64 / Python 3.13 / V8`; see `docs/access_trace_text.md`)
- Linux release wheels: `.github/workflows/release-linux.yml`
- Windows release lane: `.github/workflows/release-windows.yml`
- macOS arm64 release lane: `.github/workflows/release-macos.yml`

## 6. How To Resume Safely After Context Loss

Read, in this order:

1. `AGENTS.md`
2. `CLAUDE.md`
3. `docs/current_status.md`
4. `docs/next_tasks.md`
5. `docs/decision_log.md`
6. `docs/api_contract.md`
7. `docs/architecture.md`

Then scan recent commits and only after that start code changes.

## 7. Recommended Editing Discipline

- For new runtime behavior, update tests first or alongside code.
- For milestone completion, update the milestone note or summary doc.
- For project-direction changes, update `docs/decision_log.md`.
- For resume-context changes, update `docs/current_status.md` and
  `docs/next_tasks.md`.

## 8. Current Resume Fact

If you only remember one thing:

> `HEAD` is not an M1-only repository; verified implementation is through
> M11-52 (Window messaging — `postMessage` with structured clone, bounded
> target origins, async FIFO timer delivery, and `MessageEvent`), green on real
> V8 (Linux + Windows + macOS arm64) on `2026-11-03` and merged to `master` on
> the fork (`pakeli/iv8-runtime`); upstream sync is out of scope. It follows
> M11-51 (Window event handler attributes), M11-50 (Window scroll/focus/UI
> completion), M11-49 (HTML string APIs and variadic tree methods), M11-48
> (Node foundation), M11-47 (Document identity), M11-46 (`document.cookie`),
> and M11-41..M11-45 (BOM viewport/media/device metadata, verified on
> `2026-10-30`). **Window is prioritized above Document**; Document
> `write`/import-adopt are later.
> The post-M11 host access trace steps 1–4 plus the
> step-5 native BOM call, window metadata, nested metadata, static
> visualViewport, navigator.storage manager, navigator.permissions,
> matchMedia-result, legacy-navigator, and window-alias groups are also verified
> (commit `b936307`), completing the step-5 object coverage. Steps 6a–6h
> (summaries, method references, delete/enumeration/define, explicit
> has/descriptor query wrappers, Reflect target metadata, native summaries, and
> synchronous exception metadata) are verified at commit `bd148c2`; step 7
> (`Page.access_trace_report()` and the usage workflow) is verified at commit
> `c678ede` (release-tested tree `62af2e6`), including a macos-14 fallback
> macOS arm64 wheel build; see `docs/m11_41_45_report.md`,
> `docs/m11_46_report.md`, `docs/m11_47_report.md`,
> `docs/m11_48_report.md`, `docs/m11_49_report.md`,
> `docs/m11_50_report.md`, `docs/m11_51_report.md`,
> `docs/m11_52_report.md`, `docs/host_access_trace.md`, and
> `docs/host_access_trace_workflow.md`. Subsequent Cookie, URL, query-codec,
> Base64, and HTML entity extractions are verified. The subsequent readable
> access-log presentation is verified on source `1599fd5`: Linux `41848358166`,
> Windows `41848373389`, macOS arm64 fallback `41850244647`. The full suite now
> collects 1880 items; each release lane reports `1878 passed, 2 skipped`.
> See `docs/page_cookie_refactor.md`, `docs/page_url_refactor.md`,
> `docs/page_query_refactor.md`, `docs/page_base64_refactor.md`,
> `docs/page_html_entities_refactor.md`, and `docs/access_trace_text.md` for
> boundaries and artifacts.
