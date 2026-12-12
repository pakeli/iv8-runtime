# MON-A3 symbol protocols, independent receivers and read-only writes

On 2026-12-12, `liv8 1.0.6` passed local macOS arm64 tests on CPython 3.11.18 and V8 15.0.245.19. The cross-platform release matrix is pending. No remote run or artifact IDs exist for this local verification.

## Rollback point

The annotated local tag `v1.0.4` points to `626f3fa787abd5a49989f2588107820a69b38a4c`, tree `2ca23aa6053456cde83783a7993246718dc767fe`. All 205 build inputs read back from the tag match the [1.0.4 manifest](../data/review-repair-1.0.4-2026-12-12/source-manifest.json). The branch `codex/bom-10-crypto-storage` stays at the same commit. MON-A3 lives on `codex/mon-a3`. The previous [1.0.4 wheel](../data/review-repair-1.0.4-2026-12-12/dist/liv8-1.0.4-cp311-cp311-macosx_11_0_arm64.whl) and its isolated installation remain available for comparison.

## Behavior

### Symbols

- `Page(mode="debug")` marks symbol keys with `member_kind="symbol"`. Well-known keys use the actual engine symbol identity. The runtime captures `Symbol.species` and `Symbol.matchAll` during installation because the pinned SDK lacks dedicated accessors for them.
- A missing symbol on a native host, Window, live DOM collection, attribute map, plugin collection or Storage can produce a `get_probe` with `resolution="missing"`. The walker stops at Proxy prototypes and checks up to 128 objects. It never calls a user getter to determine whether a property exists. The existing `Symbol.toStringTag` data hooks and suppression of implicit tag reads stay in effect.
- Installed iterator aliases retain their original function identities. Defining prototypes record the reads on the collection, CSS, EventCounts and file-system paths. The internal returned-structure handlers capture actual reads, including absent ones returning `undefined`. A user replacement keeps native JS lookup behavior.
- Explicit existence and descriptor wrappers share the symbol format. A symbol's description is diagnostic text. Two user-created symbols with the same description can display the same text. A custom symbol cannot impersonate a well-known key.

For example, these are three distinct reads on a cached Navigator.

```text
GET navigator[Symbol.iterator] -> undefined
GET navigator[Symbol("Symbol.iterator")] -> undefined
GET navigator["Symbol.iterator"] -> undefined
```

### Rejected receivers

- Live collection length getters, `item` and `namedItem` reject a plain object or a receiver of the other collection kind. The six bindings follow the Chrome fixture in both modes. Native getter and method names, arity, source, prototype ownership and constructability are checked. In particular, `HTMLAllCollection.prototype.item.length` is 0 and `HTMLCollection.prototype.item.length` is 1.
- Rejected collection operations use the defining prototype for attribution. The console task `run` and EventCounts iterator `next` rejection paths record the original exception. Independent callback paths can use generation-owned family tokens for Proxy receivers, including revoked proxies. Tests cover Storage, Blob and MutationObserver as well as cached calls via `call` and `apply`.
- These diagnostics do not convert arguments, invoke receiver traps or change a synchronous exception into a Promise. MON-A4 covers asynchronous settlement separately.

### Read-only assignments

The debug Window template and the intercepted host and collection instances observe attempted writes before V8 applies the assignment rules. The Page layer supplies the template. Bare `JSContext` and prod pages retain the default V8 global template. Activating the private test capture after creating a prod page does not retrofit the debug Window template.

| Observed operation | Event | Resolution | Outcome |
|---|---|---|---|
| Write to a known read-only property or getter without a setter | `set_attempt` | `read_only` | `attempted` |
| Forwarded set trap returns false without a known read-only descriptor | `set_attempt` | `rejected` | `rejected` |
| Writable native setter returns normally | `set` | Existing behavior | `returned` |

A read-only attempt carries the supplied value summary. The engine still determines the strict-mode exception, sloppy-mode no-op or `Reflect.set` result. A writable shadow or a user setter takes precedence. A direct assignment to an uninstrumented plain prototype, engine rejection before any native callback, or a dynamic Proxy chain can remain unobserved. No new general-purpose user object instrumentation, JS-visible globals, browser capabilities or Python APIs were added.

## Local validation

The [offline probe](../test/fixtures/mon_a3/probe.js) ran in Google Chrome 158.0.8127.109 on macOS arm64 with headless mode, a temporary profile, a local file, no user activation and extensions disabled. [Captured results](../test/fixtures/mon_a3/chrome.json) include the script SHA-256, execution conditions, native signatures, cross-interface rejection checks and write outcomes. [Focused pytest coverage](../test/test_mon_a3_monitoring.py) checks the reference in both modes without launching a browser. The macOS, Windows and Linux release focus lists include the same module.

| Check | 1.0.6 result |
|---|---|
| MON-A3 | 48 passed |
| Focused regression suite | 947 passed, 1 skipped |
| Move audit | 83 passed |
| Full offline suite | 3841 passed, 2 skipped |

The full-suite skips target the V8-free skeleton. One earlier 1.0.6 run exposed a strict-mode VisualViewport assertion that still expected no attempt event. The updated test checks both the original exception and the new event. The final run completed from the beginning after an interrupted run. The runtime wheel stayed unchanged during those test updates.

## Source and artifacts

Both build manifests bind the 1.0.4 base commit and tree above to the hashes of all 205 build inputs. Each build changes 23 inputs from that base. The linked receipts and wheels are local artifacts under ignored `data/`. Each wheel was installed in a fresh `venv` under its version's artifact directory. The package versions and all 14 installed files were checked against the respective wheel. No existing environment needed a backup or replacement.

- **1.0.6** · `liv8-1.0.6-cp311-cp311-macosx_11_0_arm64.whl`, 11,690,218 bytes, SHA-256 `abf02ef2fbf0c736fe63534e8e3332bcfb69a72307d0c9dcd21b1b8f1f37edda`. [Source](../data/mon-a3-1.0.6-2026-12-12/source-manifest.json), [build patch](../data/mon-a3-1.0.6-2026-12-12/build-inputs.patch), [installation](../data/mon-a3-1.0.6-2026-12-12/installation.json), [verification](../data/mon-a3-1.0.6-2026-12-12/verification-manifest.json), [full log](../data/mon-a3-1.0.6-2026-12-12/full-isolated.log).
- **1.0.5** · The first build missed getter-only attempts and double-escaped custom symbols. Initial existing tests also expected the old private constructor and trace format. The original full suite had 3778 passes, 15 failures and 2 skips. The first MON-A3 checks had 30 passes and 10 failures. The failed wheel and [verification record](../data/mon-a3-2026-12-12/verification-manifest.json) were retained. The corrected build received a new patch version under the repository build policy.
