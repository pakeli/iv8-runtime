# Page construction monitoring modes

Updated `2026-11-28`: constructor mode is the only public browser API access-log
configuration. The user explicitly removes `load(mode=...)` as well as the
former manual trace control/read/report family; see `mode_only_logging.md`.
Originally authorized `2026-11-16` through a `Page.load()` mode, the interface is
now configured once when constructing a Page. This is a Python layer over the
existing native access trace; it does not extend the M1 kernel.

## Contract

```python
page = iv8.Page(environment=None, mode="prod")
page.load(html, base_url, scripts=None, resources=None)
```

- Constructor `mode="debug"` starts logging after native environment setup.
  It applies immediately, including `eval()` and pumps before the first load.
  Every load retains debug and resets the internal batch after native setup,
  before the first HTML or host-supplied script.
  Readable trace lines are automatically printed to standard output after
  `load`, `eval`, and each manual event-loop pump. No manual start/read is needed.
- Constructor `mode="prod"` (the default) leaves access logging disabled.
  It preserves V8's original Function.prototype.toString and
  Object.prototype.toString functions without monitoring Proxies. Debug installs
  those observers before user code and after each reload; Inspector can identify
  them as Proxies in debug. See `debug_only_to_string.md`.
  It does not enable or disable separately configured watch channels, Inspector,
  console output, or asynchronous-error capture.
- Only `"debug"` and `"prod"` are accepted. Other types, including `None`, raise
  `TypeError`; other strings raise `ValueError`. Constructor mode is keyword-only
  and validated before native allocation or the V8-availability check.
- Mode stays fixed for the Page lifetime. To use another mode, construct another
  Page. `load(mode=...)` raises `TypeError` before loading or executing scripts,
  even for `None`; there is no compatibility keyword or public mode setter.
  The existing positional environment and four positional load arguments remain
  supported, and load arguments are validated before replacing the document.

Automatic output consumes the internal event buffer at each Python execution
boundary. There is no public read/peek/report API or manual filtering/capacity
configuration. From 1.2.0 each batch accepts up to 16,384 synchronous
events and 8 MiB of text metadata, with a separate 8 MiB asynchronous budget.
Overflow is reported using the dropped-event counts. Events are buffered while native
JavaScript is running; printing does not call Python from JavaScript or start a
background thread. Very long individual calls can use substantial memory.

Output shows API activity and current iv8 results: absent property reads print
`undefined`, native method references print `<Function>`, and calls print their
captured values or real exceptions. No missing-API classification is added; see
`mode_output_values.md`.

Failed user scripts still emit their recorded accesses and propagate their
original exceptions. A per-Page guard spans execution, reload and automatic
output; overlapping execution, reload and disposal reject with
`JSContextBusyError` rather than draining another thread's unfinished entries.
Ordinary output/formatting errors do not replace a JavaScript result or exception;
Python interrupts and process-exit signals retain their normal control behavior.
Each Page controls its own mode and buffer. Internal environment installation is
discarded before the debug session starts, rather than printed as user API use.
The user-origin trace layer excludes native setup, synthetic lifecycle event
creation and state bookkeeping before event/capacity accounting. An empty load
prints nothing; user lifecycle handlers and scripts still produce their actual
API entries. See `docs/access_trace_origins.md` for callback/coercion provenance.

## Example

```python
with iv8.Page(mode="debug") as page:
    page.load("<script>navigator.language</script>", "https://example.test/")
    page.eval("navigator.userAgent")  # prints the captured GET lines
    page.load("<script>screen.width</script>", "https://example.test/")

with iv8.Page() as page:  # mode="prod" by default
    page.eval("navigator.userAgent")  # no API access-log output
```

## Scope and acceptance

This mode controls when existing monitoring runs and how its log is delivered.
It does not claim complete browser API observation: the `2026-11-16` audit's
prototype, invalid-receiver, symbol/query and returned-object gaps remain open.
Their evidence is in `data/environment-monitoring-2026-11-16/audit/summary.json`.

Acceptance covers HTML/external/host scripts and lifecycle callbacks, subsequent
evals (including before first load), every event-loop pump, exception preservation,
reload persistence, constructor validation, rejection of the removed load keyword,
removal of the old public APIs, per-Page isolation and long calls
without the former manual capacity limit. Local results and artifact identities belong in
`docs/page_monitoring_modes_report.md`. Cross-platform release verification and
shared SDK deployment are separate from local implementation and acceptance.
The subsequent user-requested PR #32 release matrix is verified on source
`aa72e50` in all 12 lanes; see `docs/monitoring_release_report.md`.

The historical release records above precede mode-only interface removal.
Current removal validation is in `mode_only_logging_report.md`; those old
records do not mark the breaking change cross-platform verified. Constructor-only
mode implementation and build evidence are recorded in `page_constructor_mode.md`.
