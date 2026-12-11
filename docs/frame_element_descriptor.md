# Window.frameElement descriptor repair — 2026-12-06

## Approved compatibility slice

Correct only the existing single top-level `window.frameElement` binding.
It remains `null`; this does not add child contexts, cross-origin access,
navigation, or networking. `window.top` remains non-configurable.

Chrome 158.0.8127.107 in an isolated headless `about:blank` page exposes an
enumerable, configurable accessor with a native `get frameElement`, length 0,
no own `prototype`, and no setter. The getter rejects an unrelated receiver.
Ordinary strict assignment fails, but `Object.defineProperty` can replace it.
The reference probe makes no target-site requests and does not attach to the
user's browser. Fixture: `test/fixtures/frame_element_descriptor/`.

liv8 0.0.2 instead exposes a non-configurable read-only data descriptor, so a
script's legitimate accessor replacement throws. A source-bound offline VM
trace independently identified this operation as the first branch divergence
in an archived parent bootstrap. Native API tracing and JS shims exposed the
issue; no expected result or challenge-success state is inserted by this fix.

The implementation uses the existing non-constructable native method factory
and a real accessor descriptor. API monitoring records actual getter invocation;
descriptor inspection itself does not invoke the getter. A new Page generation
restores the native accessor after a script replacement or deletion.

## Validation and artifacts

Candidate: liv8 0.0.3, locally verified on macOS arm64 / CPython 3.11.18 with
V8 15.0.245.19. Other platform/ABI release lanes are not claimed verified.

- Before repair: 3 failed, 1 passed in the new browser-reference checks.
- Focused descriptor, monitoring, Window aliases and existing BOM checks: 26 passed.
- Full suite in the candidate environment: 3751 passed, 2 skipped (61.81 seconds).
  The two skips are the V8-free skeleton tests. An earlier run from the build-tool
  interpreter had one `-I` child-process import failure because that interpreter
  did not have liv8 installed; switching to the candidate's own interpreter
  resolved it without changing the test or rebuilding the wheel.
- All 205 build inputs matched `data/frame-element-2026-12-06/source-manifest.json`
  prior to the `2026-12-11` version baseline promotion to `1.0.0` below (where only
  `pyproject.toml` changed from `0.0.3` to `1.0.0` while all 204 C++/CMake/Python
  runtime inputs stayed identical). All 14 packaged files in the independent `0.0.3`
  installation match the `0.0.3` wheel byte for byte.
- Wheel: `liv8-0.0.3-cp311-cp311-macosx_11_0_arm64.whl`.
  SHA-256: `6628f5a2542051df4a5189eb9dc28a2bdb773e3ea8308a6418acdbc3de2dbd4d`.
- Evidence: `data/frame-element-2026-12-06/` (`source-manifest.json`, `build.log`,
  `focused.log`, `full-isolated.log`, `installation.json`). The manifest records
  the Git base and each uncommitted build input. No CI run or remote artifact was created.
- Installation: `/Users/lil/Desktop/iv8-runtime/data/frame-element-2026-12-06/venv`.
  Old wheels and the user's existing iv8-test installation remain preserved.

The archived parent bootstrap, executed without source instrumentation after
the repair, now produces diagnostics, marker and compatibility observations
equal to the recorded browser sample. A separate instrumented trace follows
the same 134 post-marker dispatch steps as the Node reference; the old binding
took a 152-step path through the redefinition exception. Detailed site-specific
evidence remains under the task's `reverse-records/js-environment-20261206/`.

This generic API repair does not establish a fresh-session ISBNdb 403→200 flow.

## 1.0.0 baseline promotion — 2026-12-11

Per user direction before committing the working tree and starting Mainline A
trace-microscope work (which will bump to `1.0.1`), package metadata in
`pyproject.toml` is promoted to `liv8 1.0.0` (`2026-12-11`), release-gate test
lists and `.gitattributes` are synced for `frame_element_descriptor`, and a fresh
macOS arm64 / CPython 3.11.18 wheel is built and verified against pinned V8
`15.0.245.19`. Other platform/ABI release lanes remain pending.

- Build inputs: 205 recorded in `data/liv8-1.0.0-2026-12-11/source-manifest.json`
  (204 runtime C++/CMake/Python inputs identical to `0.0.3`; only `pyproject.toml`
  changed `0.0.3 -> 1.0.0`).
- Focused package identity, version separation, descriptor and Window monitoring
  checks: 97 passed (2.63 seconds).
- Move-audit tool and regressions: 83 passed (1.97 seconds).
- Full offline suite in the isolated `1.0.0` installation: 3751 passed, 2 skipped
  (65.03 seconds).
- Wheel: `liv8-1.0.0-cp311-cp311-macosx_11_0_arm64.whl` in
  `data/liv8-1.0.0-2026-12-11/dist/`.
  SHA-256: `309d83c48387e1fbd00a5fb54e5009be7c8f79f83a66fd48e98e5f77c68f289a`.
- Installation: `/Users/lil/Desktop/iv8-runtime/data/liv8-1.0.0-2026-12-11/venv`
  (`installation.json` verifies `liv8.__version__ == "1.0.0"` and all 14 packaged
  files byte for byte). Historical `0.0.3`/`0.0.2`/`0.0.1` wheels and user
  environments remain untouched.
