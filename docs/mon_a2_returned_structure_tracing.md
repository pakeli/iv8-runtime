# MON-A2 — secondary field and index read tracing on host-returned structures (`liv8 1.0.2`)

Date: `2026-12-11`

Status: **Locally verified on macOS arm64 / CPython 3.11.18 (`liv8 1.0.2` working-tree candidate); cross-platform release lanes pending.**

## Review follow-up on 2026-12-12

The original 1.0.2 scope and results below are historical. [Review repairs in 1.0.3 and 1.0.4](mon_a2_review_repairs.md) correct getter receivers, History cloning, the vibration array path, hasOwnProperty and temporary identity retention. The new report includes the Chrome comparison, M1 conversion checks and local build receipts.

## Approved scope

`MON-A2` is Stage 2 of Mainline A (trace-microscope completeness). In `liv8 1.0.1`,
host APIs returning plain JavaScript arrays or dictionaries logged only their outer
summary (`-> <Array>` or `-> <Object>`), leaving subsequent index reads
(`navigator.languages[0]`), length checks (`navigator.languages.length`), nested
dictionary reads (`navigator.userAgentData.brands[0].brand`,
`(await navigator.storage.estimate()).quota`, `performance.toJSON().timing.navigationStart`),
and missing sub-property probes (`estimate.usageDetails -> undefined`,
`uaValues.architecture -> undefined`, `languages[9] -> undefined`) unobserved.

`MON-A2` closes this gap strictly in `Page(mode="debug")` (when `AccessTrace` is active)
while keeping `Page()` / `Page(mode="prod")` on 100% raw V8 `Array` / `Object` values:

1. **Zero-overhead `prod` path**:
   - When `AccessTrace` is disabled (`Page()` / `Page(mode="prod")`), `trace_returned_structure`
     returns the raw `v8::Array` or `v8::Object` directly without allocating handlers or
     Proxies.

2. **Shape- and semantics-preserving `debug` observation**:
   - Uses a pure C++ `v8::Proxy` whose null-prototype handler carries an internal-field
     embedder tag (`InternalFieldCount == 3`: token, generation-owned `ApiTraceStoreHost`
     identity, and readable structure label) and invokes pristine V8 `Reflect` builtins
     captured at context initialization (immune to user `Object.prototype` or `Reflect`
     monkey-patching).
   - Preserves `Array.isArray`, `Object.getPrototypeOf`, `instanceof Array` / `Object`,
     `Object.isFrozen` and `Object.freeze` / `Object.preventExtensions`, own data
     descriptors (`{value, writable, enumerable, configurable}`), `JSON.stringify`, and
     cached singleton identity (`PerformanceObserver.supportedEntryTypes ===
     PerformanceObserver.supportedEntryTypes`).
   - Transparently unwraps internal returned-structure Proxies (never user `Proxy` objects)
     across `access_value_summary` (`-> <Array>`), `to_py=True` / `JSValue.to_py()`,
     `structuredClone` / `postMessage`, `history.pushState` / `replaceState`,
     `Object.prototype.toString`, and C++ array-argument checks (`Blob`, `MutationObserver`
     `attributeFilter`, `MessageEvent` `ports`, `navigator.vibrate`).
   - Integrates with `MON-A1` (`resolve_native_api_target`) so `Reflect.has`,
     `Object.hasOwn`, `hasOwnProperty`, `Object/Reflect.getOwnPropertyDescriptor`,
     `Object.getOwnPropertyDescriptors`, `Object.keys`, `Object.getOwnPropertyNames`,
     `Object.getOwnPropertySymbols`, `Reflect.ownKeys`, `Object/Reflect.defineProperty`,
     and `Reflect.deleteProperty` emit a single event without duplicate inner trap hits.
   - Symbol property reads (`Symbol.iterator`, `Symbol.toStringTag`, etc.) pass through
     unrecorded in `MON-A2`; Symbol protocol tracing belongs to `MON-A3`.

3. **Covered host-returned structure surfaces**:
   - **Navigator & Identity**: `navigator.languages`, `NavigatorUAData.brands` (frozen) +
     `NavigatorUADataBrand` items, `NavigatorUADataJSON` (`toJSON()`), `UADataValues` +
     `NavigatorUAData.fullVersionList` (`getHighEntropyValues()`), `navigator.gamepads`
     (`getGamepads()`), `navigator.relatedApps` (`getInstalledRelatedApps()`).
   - **Storage, Locks & Media/Capabilities**: `StorageEstimate` (`navigator.storage.estimate()`,
     `StorageBucket.prototype.estimate()`) + `StorageUsageDetails`, `LockManagerSnapshot` +
     `LockManagerSnapshot.held` / `LockManagerSnapshot.pending` + `LockInfo`,
     `MediaCapabilitiesInfo` (`decodingInfo()` / `encodingInfo()`),
     `MediaKeySystemConfiguration` + nested capability/type arrays +
     `MediaKeySystemMediaCapability`, `MediaDevices.devices` (`enumerateDevices()`),
     `MediaTrackSupportedConstraints` (`getSupportedConstraints()`),
     `MediaTrackCapabilities` (`InputDeviceInfo.prototype.getCapabilities()`),
     `MediaDeviceInfoJSON` (`MediaDeviceInfo.prototype.toJSON()`),
     `DOMRectJSON` (`DOMRectReadOnly.prototype.toJSON()`).
   - **Performance & Observers**: `PerformanceJSON` + nested `PerformanceTimingJSON` and
     `PerformanceNavigationJSON` (`performance.toJSON()`, `timing.toJSON()`,
     `navigation.toJSON()`), `PerformanceEntryJSON` (`PerformanceEntry.prototype.toJSON()`),
     `PerformanceEntryList` (`performance.getEntries*()`),
     `PerformanceObserver.supportedEntryTypes` (frozen singleton),
     `PerformanceObserver.records` (`takeRecords()`),
     `PerformanceObserverEntryList.entries` (`entryList.getEntries*()`),
     `PerformanceObserverCallbackOptions`.
   - **DOM & Forms**: `NodeList` (`querySelectorAll`, `getElementsByName`, `childNodes`,
     `children`, `document.forms`/`images`/`links`/`anchors`/`embeds`/`plugins`/`scripts`,
     `select.options`) and `ValidityState` (`control.validity`). `MutationObserver`
     `records` and `MutationRecord.addedNodes`/`removedNodes` intentionally retain their
     frozen `docs/mutation_record_monitoring.md` plain-array quiet-delivery contract.
   - **Host Promise settlement hygiene**: `resolve_host_promise_value` suppresses the
     single internal outer `ResolvePromise` `.then` check on newly resolved host
     structures while executing `Reflect.get(target, "then", receiver)` in user origin so
     user-defined `Object.prototype.then` / `Array.prototype.then` getters retain exact
     user-origin attribution.

## Verification & artifact evidence (`2026-12-11`)

- **Git base (`HEAD`)**: `595171d072cc91b52b0a2043b9a705b74d4772ce` (`liv8 1.0.1`, tree `21948ba47037c3e57bc6d2963a2837e5f95266a7`), with working-tree build inputs frozen in `data/mon-a2-2026-12-11/source-manifest.json` (`205` total build inputs; `26` modified from `1.0.1`).
- **Built wheel**: `data/mon-a2-2026-12-11/dist/liv8-1.0.2-cp311-cp311-macosx_11_0_arm64.whl` (`11,679,054` bytes), SHA-256 `94fc157545dda5fefdcaeb489623c2c62b439f4684c09d4e195cd3b05309d985`.
- **Isolated installation**: `data/mon-a2-2026-12-11/venv` (`CPython 3.11.18`, `V8 15.0.245.19`); all `14` packaged `liv8/*` files verified byte-for-byte in `data/mon-a2-2026-12-11/installation.json`. User environments and historical `1.0.1` / `1.0.0` / `0.0.3` / `0.0.2` / `0.0.1` wheels remain untouched.
- **Test results** (`data/mon-a2-2026-12-11/verification-manifest.json`):
  - Focused (`16` modules, `data/mon-a2-2026-12-11/focused.log`): **318 passed**
  - Move-audit (`2` modules, `data/mon-a2-2026-12-11/move-audit.log`): **83 passed**
  - Full offline regression suite (`data/mon-a2-2026-12-11/full-isolated.log`): **3759 passed, 2 skipped**
  - Release gates updated in `.github/workflows/release-macos.yml`, `.github/workflows/release-windows.yml`, and `tools/build_linux_wheels.sh` to include `test/test_mon_a2_returned_structure_tracing.py`; cross-platform release lanes remain pending.
