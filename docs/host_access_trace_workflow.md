# Browser API logging workflow

Updated: `2026-11-28`. The public manual trace controls and aggregated Page report
have been removed at the user's request. Mode is the supported access-log entry
point; see `mode_only_logging.md` for the breaking change and verification status.

## Usage

```python
import iv8

with iv8.Page() as page:
    page.load("<html><body></body></html>", "https://example.test/", mode="debug")
    try:
        page.eval("navigator.userAgent; navigator.missingExample;", name="example.js")
        page.run_until_idle(max_steps=200)
    except iv8.JSError:
        # Accesses made before the failure have already been printed.
        raise
```

`debug` enables the native observation hooks before HTML or supplied scripts.
Readable GET/SET/CALL/missing-access lines are automatically printed after load,
eval and each explicit event-loop pump. `prod` disables and clears this logging;
omitting mode preserves the current mode, with a fresh Page starting quiet.
Per-Page execution guards include output delivery so competing operations cannot
consume an unfinished batch. Independent Inspector/watch controls and console
logging keep their established contracts.

## Interpreting output

```text
GET window.navigator -> <Navigator>
GET navigator.userAgent -> "..."
GET navigator.missingExample -> <missing>
```

The log proves observed execution paths only. A missing property can be a feature
probe, a custom application member or a genuine browser gap; unexecuted branches
remain unknown. An existing method can reject an unsupported execution profile
without being an absent property. Current logging coverage limits remain in
force, and mode does not enable networking or automatic background execution.

Known direct native hosts display their interface types (such as HTMLDocument,
Navigator or HTMLDivElement); unknown hosts and ordinary objects retain generic
summaries. This uses native metadata, not script getters or toString. See
`mode_host_type_labels.md`.

Batches are consumed after output. There is no public raw snapshot, filter,
capacity knob or Page aggregation API. Use normal stdout capture for retaining
readable output. The repository's offline scenario utility uses the same mode
path internally and produces bounded, redacted scenario diagnostics; see
`offline_scenarios.md`. It does not restore the removed public methods.

## Historical evidence

The former step-7 aggregation API was verified in the historical 2026-11-02
candidate `c678ede` (release-tested tree `62af2e6`). Its old API contract is
superseded at HEAD; historical release receipts are not rewritten as tests of
this removal. Native event capture, provenance and format tests continue to
protect the mode path. Current validation belongs in `mode_only_logging_report.md`.
