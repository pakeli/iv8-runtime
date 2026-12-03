# Constructor-only Page logging mode

Date: `2026-11-28`

Status: **Implemented and locally verified on macOS arm64 / Python 3.11;
cross-platform release verification pending.**

The user requests `with iv8.Page(mode="debug") as page:` and explicitly removes
`load(mode=...)`. The public constructor becomes
`Page(environment=None, *, mode="prod")`. Only `"debug"` and `"prod"` are accepted;
other types (including `None`) raise `TypeError`, and other strings raise
`ValueError`, before native allocation and the V8-availability check. The existing
positional environment parameter remains supported.

Debug starts after native initialization and covers every subsequent load,
eval and event-loop pump, including eval/pump calls before the first load. Each
execution prints its completed native API log, including entries captured before
a script error. A reload retains the chosen mode and clears native setup noise
before executing its scripts. Default/prod Pages remain quiet. This only controls
existing API access logging; independent console/watch/Inspector/error channels
retain their contracts and existing coverage limits still apply.

Updated `2026-11-29`: only debug installs the two intrinsic toString monitoring
Proxies. Default/explicit prod retains the original V8 functions across reloads.
Mode-specific Inspector checks and current evidence are in `debug_only_to_string.md`.

`load(html, base_url, scripts=None, resources=None)` no longer accepts a mode
keyword. Python rejects any such argument before changing page state. There is
no mode alias or setter; a different mode requires a different Page. The original
four positional load arguments remain supported.

Implementation belongs entirely to the Python Page layer; the M1 JSContext
contract, browser binding shapes and native event instrumentation are unchanged.
Tests and the offline scenario runner must use constructor mode. Verification
prioritizes macOS arm64 / Python 3.11, tests actual installed-wheel output, covers
validation before allocation and in V8-free builds, then runs the full suite.
Cross-platform release verification remains separate.

## Local validation

The V8-linked Python 3.11.18 wheel passes **741 focused tests** across the 14
changed test modules and **3646 passed, 2 skipped** for the full suite. A fresh
V8-free wheel passes the import/scope/constructor contract checks: **47 passed,
1 skipped**. These checks include constructor validation before native allocation,
cleanup preserving initialization exceptions, silent setup, actual output from
load and eval, all seven pumps before first load, reload persistence, rejected
load mode without state changes, Page isolation, concurrency and output failures.
Existing diagnostic-tool redaction and timeout checks remain covered.

This working-tree candidate is based on `4725e9f`. Exact hashes for 523 runtime,
test and build paths (including the earlier deleted test) are recorded in
`data/constructor-mode-cp311-2026-11-28/verification-manifest.json`, alongside
the build/test logs and XML reports. The wheel is
`iv8-0.0.1-cp311-cp311-macosx_11_0_arm64.whl`; its SHA-256 is
`fef80665fb6b83b3c86f51016567eabdea209ca58849e69de80e0d3e9e76734b`.
Wheel RECORD integrity, all eight Python facade files, native ABI/architecture,
macOS 11.0 minimum and bundled licenses were checked. The native binary matches
the preceding cp311 build; only the Python interface and diagnostic consumer
changed. No shared SDK replacement or remote release verification is claimed.
