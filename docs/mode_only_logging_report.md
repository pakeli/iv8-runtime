# Mode-only logging removal and local validation

Date: `2026-11-28`

This report preserves the original manual-API removal evidence. The subsequent
constructor-only mode change removes the load keyword as well; its current
contract and validation are in `docs/page_constructor_mode.md`.

Status: **Implemented and locally validated on macOS arm64 / Python 3.13;
cross-platform release verification pending for this breaking API change.**
Base commit: `8fd1972`; exact pre-commit source/deletion hashes and native/wheel
hashes are in `data/mode-only-2026-11-28/verification-manifest.json`. Earlier
release and ordinary-CI success records refer to their original fixed sources,
not this change.

## Removed and retained

The user explicitly selects mode-only API access logging. The four public Page
methods `start_access_trace`, `stop_access_trace`, `read_access_trace` and
`access_trace_report` are deleted, along with old native binding names, manual
type whitelist/filter support, configurable event capacity, peek/clear variants,
parameter validation and the public aggregation implementation. No compatibility
aliases are added. Production Python/native/tool code has no calls to these
removed names; only absence tests and historical documentation mention them.

`load(mode="debug" / "prod" / None)` preserves its established automatic
output, exception, reload, Page isolation, interruption and busy/disposal rules.
Native capture/provenance/completion/formatting remains its internal engine.
The private bridge is limited to a Boolean logging switch and an always-draining
batch consumed by mode output. Native control/reads obtain the context operation
guard before mutating logging state. The independent Inspector/watch and
async-error/navigation APIs are outside this removed family.

The offline diagnostic runner now loads in debug mode and consumes mode batches
inside its tool-specific Page subclass. It retains redacted reports, first errors,
timeouts and phase checkpoints without exposing raw logs. Its 10,000-event
aggregate limit is distinct from the native per-call buffer ceiling; native and
aggregate drops are reported separately. Check-expression logs do not change
the frozen execution report. Capture errors are counted without printing private
exception contents.

## Regression migration

57 native instrumentation test modules use a test-only observer of actual mode
emission batches. No public Page method is monkeypatched back into existence.
Assertion-side selection does not pretend to be native filtering, and event
sequences are not rewritten. Public mode tests exercise stdout directly.

Obsolete manual-control/aggregate-report tests were removed or replaced by
absence and mode tests. Coverage is retained for native call shape, property
reads/writes, missing probes, method references/folding, symbols, receiver
identity, exception completion, user origin, returned objects, GC and formatting.
Offline tests additionally cover mode collection, multiple execution boundaries,
redaction, aggregate/native drops, failures, checks and timeout checkpoints.

## Actual local checks

- Initial mode/API/formatter/offline focused run: 203 passed and one stale
  filter-field assertion. The assertion was replaced with an absence check and
  its focused rerun passed.
- Migrated native origin/toString/node tests: **91 passed** after correcting
  assertions for unfiltered actual batches. No production behavior was relaxed
  to satisfy the former manual-filter expectations.
- Final installed V8-linked full `test/`: **3594 passed, 2 skipped**, no exclusions.
- Fresh V8-free build and import/API/scope smoke: **11 passed, 1 skipped**.
- Independent concurrency check: private mode enable/disable/drain reject a busy
  JS operation; the owner's completed entries print once without loss.
- Source scan confirms all four old callable names are absent from production
  Python/native/tool code. Python syntax and `git diff --check` pass.

Artifacts and logs: `data/mode-only-2026-11-28/`. Wheel SHA-256:
`8eff79392b6205f5fae659ca854e37b419ccb1d259b1d804086a99906423310a`.
Python facade bytes inside the wheel match the reviewed source. No shared SDK,
version tag or remote release candidate was changed by this local validation.

## Scope limits

The public logging interface is simplified; this does not claim additional
engine-wide API observation, Promise rejection attribution or completeness over
unexecuted branches. Long individual debug calls still use the existing large
native buffer, and stdout/formatting failures remain best-effort diagnostics.
The user subsequently simplifies the goal to observed API activity and actual
iv8 return values, withdrawing missing-versus-unsupported diagnosis. Current
output scope is recorded in `docs/mode_output_values.md`. Browser API execution
work follows separately selected concrete script needs.
