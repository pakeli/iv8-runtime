# Local verification of liv8 1.2.0 · 2026-12-13

**One local wheel, one failed test.** Stable remains 1.1.0. The follow-up
for the message lost at the Python boundary is source-only under 1.2.1.
There was no second build, shared installation, upload or remote run.

## Build and evidence

The [three changes](runtime_1_2_0.md) share one build from base
`b4909d6658364365ae7552a7b55bbc4e4d39fc15` (base tree
`814b56db42060440f8306628bac5962b0f235ce4`) plus the
[manifest of 210 build inputs and uncommitted files](../data/local-1.2.0-2026-12-13/source-manifest.json).
The manifest SHA-256 is `d27765188f5e284c8f868fdb23775636cd5b56adb613c370b260e47110d147d1`.
The [local input snapshot](../data/local-1.2.0-2026-12-13/source-1.2.0.zip) preserves
the exact build inputs and added tests before the exception translation follow-up.

- CPython 3.11.18, Apple Silicon macOS, deployment target 11.0, V8 15.0.245.19.
  Reused the local pinned V8 archive and checked the TF-PSA-Crypto archive.
- [liv8-1.2.0-cp311-cp311-macosx_11_0_arm64.whl](../data/local-1.2.0-2026-12-13/dist/liv8-1.2.0-cp311-cp311-macosx_11_0_arm64.whl)
  has SHA-256 `8e4139d93061643a17b2a3987ab04934db35cd0a3ef3b3e3a97ec727d1c974df`.
- The [installation receipt](../data/local-1.2.0-2026-12-13/installation.json)
  identifies a new isolated venv. All 17 files listed apart from RECORD match
  the wheel and RECORD hashes. Wheel metadata, installed version, Python sources,
  V8 version, pip check, JSContext and both Page modes passed. No previous
  installation was replaced. Local artifacts remain under ignored `data/`.

## Tests on installed wheels

| Check | Passed | Skipped | Failed |
|---|---:|---:|---:|
| [1.1.0 baseline, 10 modules](../data/local-1.2.0-2026-12-13/baseline.log) | 339 | 1 | 0 |
| [1.2.0 focused](../data/local-1.2.0-2026-12-13/focused.log) | 516 | 1 | 1 |
| [1.2.0 previous 54-module gate](../data/local-1.2.0-2026-12-13/gate.log) | 1,523 | 0 | 0 |
| [1.2.0 full offline suite](../data/local-1.2.0-2026-12-13/full.log) | 3,957 | 2 | 1 |

Both failures are the same new test,
`test_private_debug_setup_reports_missing_required_hook`. Removing
`Reflect.deleteProperty` before privately enabling debug correctly raises
`RuntimeError`, but the native stage message becomes
`Caught an unknown exception!`. The debug flag stays off. The complementary
test with a throwing getter preserved its original JS name, message and stack.
The two skips are for V8-free builds. No assertion was relaxed.

The [independent comparison](../data/local-1.2.0-2026-12-13/independent/compare.py)
matched 1.1.0 across HTTP/HTTPS replacements, DOM/BOM keys, constructor behavior,
script errors, task order, separate Pages and 32 generations over four threads.
The 593 ordinary debug lines matched byte for byte. The limit accepted 16,384
reads, reported one loss at 16,385 and 7,616 at 24,000. A 5 MiB echo argument
plus return and a 9 MiB rejection each triggered one warning. The next batch
recovered. These are observations on the installed 1.2.0 build.

With 100,000 cached Navigator language reads in one debug batch, three fresh
macOS processes per version gave median peak RSS of 393.2 MiB for 1.1.0 and
103.4 MiB for 1.2.0. The latter dropped 83,616 operations and reported them.
The [samples](../data/local-1.2.0-2026-12-13/pressure.jsonl) measure whole
processes for this workload only. The capture budgets do not cap process memory.

## Follow-up

The 1.2.1 source uses a dedicated PageSetupError and a module-local binding
translator for failures without a V8 exception. The three affected translation
units passed Clang syntax checks. Its native runtime behavior still needs a
separate build and a rerun of the failing test, focused tests and full suite.
No fault was injected into every internal V8 allocation or bootstrap stage.
Other ABIs, Linux and Windows have not run for either version.
