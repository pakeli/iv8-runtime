# Browser API logging workflow

Updated on `2026-12-12`. The public manual trace controls and aggregated Page report
have been removed at the user's request. Constructor mode is the supported
access-log entry point; `load(mode=...)` is also removed. See
`mode_only_logging.md` and `page_constructor_mode.md` for the contract and status.

## Usage

```python
import liv8

with liv8.Page(mode="debug") as page:
    page.load("<script>navigator.language</script>", "https://example.test/")
    try:
        page.eval("navigator.userAgent; navigator.missingExample;", name="example.js")
        page.run_until_idle(max_steps=200)
    except liv8.JSError:
        # Accesses made before the failure have already been printed.
        raise
```

Constructor `debug` enables the native observation hooks after initialization,
including eval/pump calls before the first load and all HTML or supplied scripts.
Readable API operations and their liv8 values are automatically printed after load,
eval and each explicit event-loop pump. Constructor `prod` is the quiet default.
Each Page retains its mode across loads; `load()` does not accept a mode argument.
Only debug installs monitoring Proxies for Function.prototype.toString and
Object.prototype.toString. Prod keeps their original V8 functions; debug retains
their call logs and Inspector-visible Proxy structure. See `debug_only_to_string.md`.
Per-Page execution guards include output delivery so competing operations cannot
consume an unfinished batch. Independent Inspector/watch controls and console
logging keep their established contracts.

## Interpreting output

```text
[https://example.test/#inline-script-1:1:1] GET window.navigator -> <Navigator>
[https://example.test/#inline-script-1:1:11] GET navigator.language -> "en-US"
[example.js:1:1] GET window.navigator -> <Navigator>
[example.js:1:11] GET navigator.userAgent -> "Mozilla/5.0 (compatible; iv8)"
[example.js:1:22] GET window.navigator -> <Navigator>
[example.js:1:32] GET navigator.missingExample -> undefined
    at <anonymous> (example.js:1:32)
```

Starting with 1.0.8, the prefix identifies a user script, line and UTF-16
column, both one-based. A name or location V8 cannot identify displays as
`[unknown]`. Confirmed missing reads, read-only or rejected writes and failures
show up to five user frames. The same displayed stack appears once per batch.
All operation lines remain in order. A returned `undefined` alone does not
expand a stack. See [MON-A5 examples and limits](mon_a5_access_locations.md).

The log shows observed API activity and the current liv8 values. Absent property
reads print `undefined`; known method references print `<Function>`, and calls
print their captured results or actual exceptions. No missing-API diagnostic
classification is added. Current logging coverage limits remain in force, and
mode does not enable networking or automatic background execution. The output
contract and validation are in `mode_output_values.md`.

Known direct native hosts display their interface types (such as HTMLDocument,
Navigator or HTMLDivElement); unknown hosts and ordinary objects retain generic
summaries. This uses native metadata, not script getters or toString. See
`mode_host_type_labels.md`.

Batches are consumed after output. There is no public raw snapshot, filter,
capacity knob or Page aggregation API. Use normal stdout capture for retaining
readable output. The repository's offline scenario utility uses the same mode
path internally and produces bounded, redacted scenario diagnostics; see
`offline_scenarios.md`. It does not restore the removed public methods.

## Asynchronous results

With MON-A4, a call such as `scheduler.postTask(() => 17)` prints the
initial Promise state. After the corresponding pump, the `PROMISE` line
identifies the same access by sequence number. Callback errors appear as
`ASYNC_ERROR`. Reading the log does not drive the event loop. A handler can
still remove an entry from the separate `read_async_errors()` buffer even if a
previous debug batch has already been printed. See [examples and limits](mon_a4_async_monitoring.md).

## Historical evidence

The former step-7 aggregation API was verified in the historical 2026-11-02
candidate `c678ede` (release-tested tree `62af2e6`). Its old API contract is
superseded at HEAD; historical release receipts are not rewritten as tests of
this removal. Native event capture, provenance and format tests continue to
protect the mode path. Manual API removal validation is in
`mode_only_logging_report.md`; constructor-only validation is in
`page_constructor_mode.md`.
