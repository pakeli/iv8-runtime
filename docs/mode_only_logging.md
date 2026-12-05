# Mode-only browser API access logging

Date: `2026-11-28`

Status: **Implemented and locally verified; cross-platform release validation
pending.** The user explicitly
requests removal of the manual access-trace interface family, keeping mode as
the browser API log entry point. This is an intentional breaking Page API
change, not a change to M1 JSContext, browser API behavior or logging coverage.

## Selected contract

`iv8.Page(mode="debug")` enables automatic readable API logs after native setup,
including eval/pump calls before the first load. Logs are printed at load/eval/pump
completion boundaries, including when the script fails. Constructor `mode="prod"`
is the quiet default. Mode is fixed for each Page and persists across loads.
Only the two strings are accepted; `None` is not a constructor mode. The user
explicitly removes `load(mode=...)`; passing that keyword raises `TypeError`
before any load. There is no compatibility keyword or public mode setter.
Output delivery, original
exception propagation, per-Page guard, independent Pages and reload semantics
remain those of `page_monitoring_modes.md`.

The subsequent display enhancement uses trusted native interface names instead
of generic HostObject markers where available; see `mode_host_type_labels.md`.
The latest user direction keeps logs to executed API activity and iv8 values:
absent property reads print `undefined`, and known method references print
`<Function>`. Missing-API diagnosis/classification is not planned; see
`mode_output_values.md`.

The following public Page methods are removed, without aliases or deprecation
wrappers: `start_access_trace`, `stop_access_trace`, `read_access_trace`, and
`access_trace_report`. Their native binding names are removed too. Manual
object-type filters, event-limit/clear/progress options, read/peek variants and
the public aggregation implementation are deleted. Existing client code must
select mode and consume its output instead of invoking those removed methods.

The existing native event instrumentation and formatter remain necessary for
mode. Their only private Python bridges are `_set_debug_logging(bool)` and
`_drain_debug_log()`. The native logger uses internal enable/disable/drain
operations, a fixed per-call debug ceiling and no manual filter. Drain always
consumes completed events; it is not a supported public raw-report interface.
No new JS-visible control API, JS-to-Python callback or background thread is
introduced. Independent Inspector/watch and async-error/navigation diagnostics
are outside this manual access-trace family and retain their existing contracts.

## Diagnostic tools and tests

The offline scenario runner constructs a debug Page and replaces the private
output-emission hook inside the tool to consume/redact batches. Its report
schema stays available as a **tool result**, not a restored Page report API.
The tool aggregates at most 10,000 events across execution boundaries, records
aggregation drops separately from native drops, and freezes diagnostics before
check expressions. This aggregate limit does not limit an individual native
debug buffer. Timeout isolation and secret redaction remain in force.

Tests observe actual mode emission batches through a test-only helper; no
monkeypatch reinstates deleted Page methods. Assertion-side selectors do not
claim native filtering. Obsolete tests for removed controls are replaced by
mode/absence checks; existing native shape, call, argument, exception, identity,
origin, GC and formatter regressions remain exercised.

Historical trace documents/release receipts describe old fixed sources. They
do not authorize the removed interface at HEAD. Current usage is mode-only.

## Verification gate

Check absence of all four methods on public/native surfaces in both build modes;
constructor debug/prod and validation, rejected load mode, load and every pump,
errors, output failures, interrupts,
concurrency, missing access, long calls and independent Pages. Run offline-tool
redaction/budget/timeout checks plus migrated native monitoring tests, then the
full installed-wheel suite. Record actual counts and source/ABI evidence in
`docs/mode_only_logging_report.md`. The subsequent constructor-only change is
recorded in `docs/page_constructor_mode.md`; cross-platform release validation
is separate.
