# MON-A4 asynchronous errors and Promise settlement

On 2026-12-12, `liv8 1.0.7` passed local macOS arm64 tests on CPython 3.11.18 with V8 15.0.245.19. Cross-platform release verification is pending. The implementation is on `codex/mon-a4`, based on MON-A3 commit `217d26e70d2de7a8c78b70c3517a9dac71bfa909`. The local rollback tag `v1.0.4` remains in place.

## Reading the log

```python
import liv8

with liv8.Page(mode="debug") as page:
    page.eval("scheduler.postTask(() => 17, {delay: 5})", name="tasks.js")
    page.advance(5)
    page.eval('setTimeout(() => { throw new TypeError("boom"); }, 0)', name="timer.js")
    page.run_timers()
```

The [local example](../data/mon-a4-2026-12-12/example.log) emitted these lines.

```text
GET window.scheduler -> <Scheduler>
CALL scheduler.postTask(<Function>, <Object>) -> <Promise #2 pending>
PROMISE #2 scheduler.postTask fulfilled -> 17
GET window.setTimeout -> <Function>
CALL window.setTimeout(<Function>, 0) -> 2
ASYNC_ERROR timer !! TypeError: boom at timer.js:1:19
```

The number after `#` identifies the original host access. A task can return a pending Promise in one batch and settle in another. Each observed return is tracked independently, including multiple returns of the same Promise. A Promise rejected with a handler still has a rejected result. The `[unhandled]` marker reports the absence of a handler at observation time.

## Boundaries and lifecycle

- Native and script-backed host calls and getters can report a real V8 Promise. Synchronous events retain their existing `outcome` and value summaries. The private debug batch adds `promise_state` to those events and returns a separate `async_events` list. The formatter emits this list after the ordinary operations. A result carries the original `origin_seq`, generation, object ID, member, label, resource and source kind. A callback throwing in a different script can have a separate exception location.
- The observer reads `Promise::State()` on return and at the existing debug drain. It only reads `Result()` after settlement. The observer does not attach handlers, read thenables, mark a rejection handled, drive an extra job, install a Promise hook or alter the clock. The order of printed observations within a batch is callback errors, host results in registration order, then unmatched unhandled rejections. This does not establish exact settlement order or timestamps.
- V8's existing rejection callback supplies candidates. A handler added in the same batch suppresses a standalone unhandled report. A rejected host result is accounted for once per originating access without an additional standalone error for that Promise. Later handlers cannot retract printed output. Arbitrary fulfilled or handled user Promise chains are outside scope.
- Callback failure coverage includes timers, frames, idle callbacks, listeners, microtasks, MutationObserver, PerformanceObserver and the existing host error paths. Synchronous evaluation errors still raise `JSError`. The new diagnostics use safe primitive summaries, ordinary string data descriptors, immutable DOMException fields and available V8 message or stack metadata. The observer avoids invoking user getters, coercion, stack formatting and Proxy traps. For arbitrary objects a type summary can be the only available detail. Exception locations use one-based lines and zero-based columns.
- Each page generation bounds observed returns awaiting inspection, standalone rejection candidates and buffered callback errors independently at 1000 entries. Pending returns become weak after the first drain. A collected Promise cannot be inspected later. Capacity losses and expired observations count toward `dropped_async_events` and a printed warning. `pending_promises` counts pending observations. Reload, tracing reset and disposal release the handles before the old isolate is destroyed.
- Debug logging is independent of the opt-in `capture_async_errors()` buffer and the call-only watch channels. The latter retain their public interfaces and lifecycles. Prod and bare `JSContext` do not enable the new observer. No new browser API, public Python trace control, networking, automatic event loop or MON-A5 feature was added.

## Local evidence

The [probe](../test/fixtures/mon_a4/probe.js) ran in Google Chrome 158.0.8127.109 on macOS arm64, headless, in a temporary profile with extensions disabled. It ran from a local file without user activation, with a 2000 ms virtual time budget and sampling at 500 ms. The [fixture](../test/fixtures/mon_a4/chrome.json) includes the probe SHA-256. Both modes preserve Promise prototypes, callback order, Blob text results, native validation errors and original rejection identity. The [pytest module](../test/test_mon_a4_async_monitoring.py) reads only the offline fixture.

| Check | Result |
|---|---|
| MON-A4 | 32 passed |
| Focused regression suite, 54 modules | 1158 passed, 1 skipped |
| Move audit | 83 passed |
| Full offline suite | 3873 passed, 2 skipped |

The two skips apply to V8-free skeleton builds. The first 26 cases on 1.0.6 had 25 failures and one pass. The first full 1.0.7 run exposed an old assertion expecting a generic object and silence on the following tick. The revised test checks the matching Promise sequence at both boundaries and silence after the result was consumed. Six additional cases exercise source attribution, adoption, native errors, bounded queues, watch channels and weak-handle compaction. The same 1.0.7 wheel passed the final suite.

A [separate lifecycle check](../data/mon-a4-2026-12-12/lifecycle.log) used three threads with independent pages across 36 generations. It checked 1440 fulfilled observations, 1440 expired weak handles, and teardown with pending scheduled tasks.

## Source and artifact

The [source manifest](../data/mon-a4-2026-12-12/source-manifest.json) and [build patch](../data/mon-a4-2026-12-12/build-inputs.patch) bind base tree `eaecc0bf1ee8e033ba1adfb0dcb67b1da1dd8c48` to all 206 inputs, including 15 changes from 1.0.6. The new source file is `src/core/async_trace.cpp`.

- [liv8-1.0.7-cp311-cp311-macosx_11_0_arm64.whl](../data/mon-a4-2026-12-12/dist/liv8-1.0.7-cp311-cp311-macosx_11_0_arm64.whl), 11,703,390 bytes, SHA-256 `17252ee8f0fa07441c819b3003fdce01301a12d9046284e299cfb3622c47aef6`.
- The [installation receipt](../data/mon-a4-2026-12-12/installation.json) records the fresh environment at `data/mon-a4-2026-12-12/venv`. The version and all 14 installed package files match the wheel. No existing environment was overwritten or required a backup.
- The [verification manifest](../data/mon-a4-2026-12-12/verification-manifest.json) and [full log](../data/mon-a4-2026-12-12/full-isolated.log) are local artifacts under ignored `data/`. There are no hosted run or artifact IDs for these checks. All three release focus lists include the new tests.
