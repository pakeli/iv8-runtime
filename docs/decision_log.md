# Decision Log

**Latest verified stable build · `liv8 1.2.1` · 2026-12-13**

Keep the single failed 1.2.0 wheel as local evidence. Give setup failures without a V8 exception a dedicated Python translation in 1.2.1. Add the four regression modules to each release gate. Assemble the verified wheels once and exclude v1.2.1 from tag rebuilds.

Build `64a061ac2258da0d443558b2e855d8ca0bad5ed3`, tree `829acfd1d34ad327a78bb6885aaf789a8a05d557`.
See [scope](runtime_1_2_0.md), [runs, artifacts and checksums](release_1_2_1.md) and [downloads](https://github.com/pakeli/iv8-runtime/releases/tag/v1.2.1).

**Previous verified stable build · `liv8 1.1.0` · 2026-12-12**

All twelve V8-linked wheels from `d1470923e5ecca4beae6d43d7459ebca89341483` (tree `7baf5da605e071c64e8a8a7b15e2db55891a17db`) passed the 1523-test gate. Each Linux x86-64 and local macOS arm64 lane passed 3898 tests with 2 skips. Each Windows x64 lane passed 3896 with 4 skips. The 16 V8-free jobs and the Linux V8 check passed. See [matrix, run IDs, artifact IDs and hashes](release_1_1_0.md), [1.0.8 freeze review](release_1_0_8_freeze.md) and [GitHub Releases](https://github.com/pakeli/iv8-runtime/releases/tag/v1.1.0).

## 2026-12-12 — Promote the 1.0.8 freeze to stable 1.1.0

Keep runtime and test sources fixed. Correct Windows fixture checkout line endings, then rebuild all twelve wheels for 1.1.0. Stage the verified wheels together with their checksum file as one GitHub release. Limit the automatic tag exception to v1.1.0 to prevent independent rebuilds from replacing verified assets. Retain the existing workflow behavior for other versions.

**MON-A5 passed local verification on 2026-12-12 with `liv8 1.0.8`.** Debug output prefixes API operations with one-based user source locations. Confirmed missing reads, write attempts and failures display up to five user frames, with repeated stacks shown once per batch. On macOS arm64 with CPython 3.11.18 the 25 new cases passed. Focused checks had 1630 passes and 1 skip, the move audit had 83 passes, and the full suite had 3898 passes and 2 skips. The freeze report above covers all 12 combinations of platform and interpreter. See [scope, measurements and receipts](mon_a5_access_locations.md).

## 2026-12-12 — Source-first debug output with selective user stacks

Implement the approved A + C, format-one plan on `codex/mon-a5` from `9ce7b954c814b8199fee1e64d664a9e0fe893962`. Prefix each operation with the nearest V8 user location. Keep an ordinary access on one line and use `[unknown]` when reliable source information is unavailable. Show a maximum of five user frames for confirmed misses, attempts and failures. Deduplicate the displayed chain per batch and preserve every access. The 4096-site cache is bounded, and its overflow path still captures locations. No new Python controls or Inspector session are required.

**MON-A4 passed local verification on 2026-12-12 with `liv8 1.0.7`.** Debug logs link host Promise results to their original accesses and report asynchronous callback failures and outstanding rejections. On macOS arm64 with CPython 3.11.18, 32 MON-A4 cases passed, the focused suite had 1158 passes and 1 skip, the move audit had 83 passes, and the full suite had 3873 passes and 2 skips. Cross-platform release verification is pending. See [MON-A4 scope and receipts](mon_a4_async_monitoring.md).

## 2026-12-12 — Observe host Promises at debug output boundaries

Start `codex/mon-a4` from `217d26e70d2de7a8c78b70c3517a9dac71bfa909`. Retain the original synchronous call or getter and correlate a separate terminal result by its sequence. Sample the V8 Promise directly to avoid attaching a reaction or changing unhandled rejection behavior. Keep pending observations weak across batches and release them on reload and teardown. The independent opt-in public error buffer retains its existing behavior.

**MON-A3 passed local verification on 2026-12-12 with `liv8 1.0.6`.** Debug mode records symbol protocol reads, additional invalid native receivers and read-only write attempts. The macOS arm64 CPython 3.11.18 suite passed 3841 tests with 2 V8-free checks skipped. Focused tests passed 947 with 1 skip, including 48 MON-A3 cases. All 83 move-audit tests passed. Cross-platform release verification is pending. See [scope and receipts](mon_a3_protocols_and_attempts.md).

## 2026-12-12 — Preserve `v1.0.4` and develop MON-A3 separately

The original branch and the local annotated tag retain commit `626f3fa787abd5a49989f2588107820a69b38a4c`, tree `2ca23aa6053456cde83783a7993246718dc767fe`. All 205 tagged build inputs match the 1.0.4 manifest. A new branch `codex/mon-a3` contains the monitoring changes. The initial 1.0.5 wheel failed local checks and is preserved. The getter-only detection and symbol formatting corrections required a separate 1.0.6 build.

Use `set_attempt` for observed read-only writes and rejected set traps. Preserve strict-mode errors and defer the assignment decision to V8. Native collection callback shapes and cross-interface receiver rejection follow the Chrome 158 fixture in both modes. The Page host supplies a debug global template without changing the bare JSContext API.

**Local rollback baseline `v1.0.4` on 2026-12-12** points to `626f3fa` on `codex/bom-10-crypto-storage`. The MON-A2 review repairs cover History state graphs, getter receivers, clone keys, vibration, hasOwnProperty, temporary trace identities and M1 conversion. The macOS arm64 CPython 3.11.18 wheel passed 509 focused tests with 1 skip, 83 move-audit tests and 3793 full-suite tests with 2 skips. Cross-platform release verification is pending. See [scope and build receipts](mon_a2_review_repairs.md).

## 2026-12-12 — MON-A2 review repair builds 1.0.3 and 1.0.4

Keep the public receiver during getter evaluation, use weak handler identities for snapshots and preserve the M1 conversion contract. The initial 1.0.3 build passed its suite. Further tests exposed depth, error-cause and buffer differences. Version 1.0.4 isolates History from the 512-level structured clone limit and delegates native leaf snapshots to V8. Both isolated wheels and their source manifests are retained.

**Previous local candidate (`2026-12-11`): `liv8 1.0.2` (`MON-A2` secondary field and index read tracing on host-returned arrays and dictionaries; working-tree candidate above committed `1.0.1`).** Fresh macOS arm64/CPython 3.11.18 wheel (`94fc157545dda5fefdcaeb489623c2c62b439f4684c09d4e195cd3b05309d985`) passes **318 focused, 83 move-audit, and 3759 passed, 2 skipped full** in an isolated installation. Cross-platform release lanes remain pending. See [scope, source and install evidence](mon_a2_returned_structure_tracing.md).

## 2026-12-11 — MON-A2 returned-structure field and index tracing (`liv8 1.0.2`)

Implement Mainline A Stage 2 (`MON-A2`) under package version `1.0.2` after committing and pushing `liv8 1.0.1` (`595171d072cc91b52b0a2043b9a705b74d4772ce`):
- V8 15.0 `JSObject::SetAccessor` ignores element indices (`it.IsElement()`), and C++ `IndexedPropertyHandler`/`NamedPropertyHandler` templates prevent `Object.freeze` / `Array.isArray`. Therefore, in `Page(mode="debug")` (when `AccessTrace` is active), wrap host-returned arrays and dictionaries in a pure C++ `v8::Proxy` with an internal-field-tagged (`InternalFieldCount == 3`), null-prototype handler invoking pristine V8 `Reflect` builtins captured at context creation; `Page()` / `Page(mode="prod")` returns the raw `v8::Array` / `v8::Object` directly with zero Proxy allocation.
- Unwrap internal returned-structure Proxies (never user `Proxy` objects) across `access_value_summary`, `to_python_deep` (`to_py=True`), `structuredClone`/`postMessage`, `history.pushState`/`replaceState`, `Object.prototype.toString`, and C++ array-parameter checks (`Blob`, `MutationObserver` `attributeFilter`, `MessageEvent` `ports`); suppress the single internal outer `ResolvePromise` `.then` probe during host Promise resolution while keeping user `Object/Array.prototype.then` getters in user origin; keep `MutationObserver` `records` and `MutationRecord.addedNodes`/`removedNodes` on their frozen quiet plain-array contract. Isolated macOS arm64/CPython 3.11.18 verification passes 318 focused, 83 move-audit, and 3759 passed / 2 skipped full; evidence: `docs/mon_a2_returned_structure_tracing.md`.

## 2026-12-11 — MON-A1 existence and structural query tracing (`liv8 1.0.1`)

Implement Mainline A Stage 1 (`MON-A1`) under package version `1.0.1` without altering `Page()` / `Page(mode="prod")` V8 builtins or browser runtime capabilities:
- Observe `'prop' in target` (`HAS`) on leaf native browser instances (`HostObject`, `PluginArray`/`MimeTypeArray`/`Plugin`, `NamedNodeMap`/`DOMStringMap`, `HTMLCollection`/`HTMLAllCollection`, `Storage`, and `CSSStyleDeclaration`) while pairing query callbacks with descriptor callbacks and same-site `SetProperty -> CreateDataProperty` suppression so assignments and descriptor reads emit no spurious `has`. Keep `window` and `Interface.prototype` free of C++ `NamedPropertyQueryCallback` because V8 15.0 `PropertyCallbackInfo<Integer>` lacks receiver/operation context and fires during `DeclareGlobals` and prototype-chain read-only assignment checks.
- Extend explicit query target resolution (`resolve_native_api_target`) to `window`, WebIDL `Interface.prototype`s/constructors, `Storage`, live DOM collections, and registered native API objects while keeping plain user objects, JS intrinsics, and `Proxy` wrappers unpolluted (`seq == 0` passthrough calls do not enter `AccessOriginKind::kRuntime`, preserving downstream `Proxy` trap visibility).
- Install debug-only structural/definition wrappers (`Object.getOwnPropertyDescriptors`, `Object.getOwnPropertyNames`, `Object.getOwnPropertySymbols`, `Object.keys`, `Reflect.ownKeys`, `Object.defineProperty`, `Reflect.defineProperty`, `Reflect.deleteProperty` alongside `Reflect.has`, `Object.hasOwn`, `hasOwnProperty`, `Object/Reflect.getOwnPropertyDescriptor`) eagerly in `Page(mode="debug")` only. Isolated macOS arm64/CPython 3.11.18 verification passes 278 focused, 83 move-audit, and 3756 passed / 2 skipped full; evidence: `docs/mon_a1_existence_and_structural_queries.md`.

## 2026-12-11 — Promote baseline to liv8 1.0.0 and reserve 1.0.1 for Mainline A

User direction: commit the current project changes (including the 2026-12-06 `window.frameElement` configurable native accessor repair and 2026-12-08 `liv8 0.0.2` Windows `cp311`/`cp312` documentation record) under package version `1.0.0`, and assign version `1.0.1` to the upcoming Mainline A trace-microscope changes. Keep all 204 C++/CMake/Python runtime inputs identical to `0.0.3`, sync release-gate focused test lists and `.gitattributes`, build and verify an isolated macOS arm64/CPython 3.11.18 `liv8-1.0.0` wheel (97 focused, 83 move-audit, 3751 passed / 2 skipped full), preserve historical `0.0.3`/`0.0.2`/`0.0.1` wheels and receipts, and create a path-limited commit excluding `Claude outputs/`, `data/`, and local environments.


## 2026-12-05 — Review and submit current project to master

The user requests code review and submission to remote master. Review the current native/Python/packaging changes and reuse the isolated liv8 0.0.2 wheel after verifying all 205 build-input hashes and 14 installed package files. macOS arm64/CPython 3.11 checks: 250 focused passed; 3747 passed, 2 skipped full; 83 move-audit passed. No runtime edits, rebuild or installation, so no version bump. Use a path-limited commit excluding local Claude outputs, environments and build artifacts; update master by normal fast-forward push. Existing release evidence remains tied to its recorded sources, with other ABI/Linux lanes pending. Evidence: `docs/liv8_package_rename.md`, pre-master review section.

## 2026-12-03 — Windows CPython 3.11 wheel for liv8 0.0.2

User-requested Windows package uses the identical 205 runtime/build inputs recorded for macOS 0.0.2, so no version increment is warranted. Freeze the working-tree source into isolated build commit `a36893f3165951b47b90da13c664d282da9a760a` (tree `1957f31cec5e09bcb52d0c709fac4d42dee0f273`); preserve LF checkout, verify the pinned Windows cache, and select only CPython 3.11. Run `47080405918` / artifact `15706621536` passed 52 focused (1 skipped), 1372 release-gate and 3745 full (4 skipped). Downloaded repaired wheel passed strict identity, source, RECORD, PE, DLL and license checks. No tag/index publication or user environment replacement. Other release lanes remain pending; evidence: `docs/liv8_windows_cp311.md`.

## 2026-12-03 — Rename the Python distribution/import to liv8

User-requested packaging change: ship `liv8 0.0.2` under `python/liv8`, with the native extension and bundled licenses in `liv8/`. Native exception translation and undefined conversion import the same package. Existing callers must update imports; no compatibility alias or new runtime functionality is added. Preserve C++ names, browser-visible defaults, logger names and historical evidence. Update the M1 contract and architecture before implementation, then build and verify an isolated installed wheel. Local macOS arm64/CPython 3.11.18 verification passed: 52 focused passed, 1 skipped; 3747 passed, 2 skipped full. Wheel metadata and isolated installation match 0.0.2; cross-platform release verification pending. See `docs/liv8_package_rename.md`.

Last reviewed: `2026-12-02`

This file records project-level decisions that are easy to lose when work moves
between machines or chat sessions.

## Confirmed Decisions

### Increment package versions and record every build's changes (2026-12-02)

After installing the PerformanceObserver build, the user requested distinct
version numbers for future changed builds and a record of each version's
changes. Use `pyproject.toml` as the single package-version source and root
`CHANGELOG.md` as the version index. Start the next changed build at 0.0.2;
later builds increment from their actual latest version. Record concrete changes,
test status, source identity, artifact hashes and installation receipts. Preserve
existing 0.0.1 artifacts with their original hashes rather than inventing earlier
version numbers. This documentation change establishes the rule and current
baseline; it does not create a new runtime build.

### Repair the first recorded ISBNdb execution blocker (2026-12-02)

Show raw logs and browser differences before modifying the runtime, as the user
requested. Add real native PerformanceObserver/EntryList behavior over the
existing mark/measure store; do not mask the missing constructor with a no-op
JavaScript object or claim unsupported resource timings. Active registrations
root observers; callbacks and entry-list contents use V8 private properties so
disconnected callback cycles can be collected. Deliver through an internal
low-priority Page task and preserve callbacks' exceptions in async diagnostics.

macOS arm64/CPython 3.11.18 acceptance: 46 focused passed and 3744 passed,
2 skipped full. Success is limited to the API contract and advancing the same
captured scripts to their next blockers. Browser manual verification passed,
but its early CDP buffer was truncated; iv8 has not completed verification.
Source, wheel, fixture and trace evidence: `docs/performance_observer.md`.

### Implement native navigator plugin and MIME collections (`2026-11-29`)

The user authorizes navigator.plugins and related collections. Replace frozen
arrays with PluginArray/MimeTypeArray and native Plugin/MimeType entries, driven
by the existing pdfViewerEnabled flag (default false). Chrome 158 captures use
real PDF-enabled/disabled profile preferences and verify native shape, lookup,
identity, mutation and Proxy/alternate-receiver behavior. Preserve original
Array.values iterator identity and illegal interface constructors.

Use a default-preserving HostObject template hook for native exotic collections;
MimeType remains an ordinary platform object so freezing works. Plugin MIME
wrappers use the existing ephemeral GC path. Truthy refresh records the current
URL as a reload intent without executing navigation, consistent with existing
Page boundaries. No new logging control or diagnostic classification is added.

Local Python 3.11 acceptance: 181 passed/1 skipped focused, 43 move-audit passed,
**3712 passed/2 skipped** full. Scope, browser references and artifact evidence:
`docs/plugin_collections.md`. Cross-platform release verification remains pending.

### Expose Plugin; keep collection behavior as separate work (`2026-11-29`)

The user requests the Plugin native interface and an implementation explanation
for navigator.plugins/PluginArray. Match the captured Chrome 158 constructor,
prototype getters/methods, descriptors, branding and original Array.values
iterator. Plugin remains an illegal public constructor; do not fabricate plugin
instances or change navigator.plugins/mimeTypes in this slice. The future native
collection work must include measured indexed/named lookup, Plugin entries and
MimeType/MimeTypeArray cross-links and identities. PDF-disabled behavior remains
unverified, and no actual plugin loading or PDF engine is planned here.

New interface tests: old wheel 11 failed, new wheel 11 passed. Local Python 3.11
checks: 155 focused, 43 move-audit, **3684 passed / 2 skipped** full. Scope,
browser evidence, future collection plan and wheel hashes: `docs/plugin_interface.md`.

### Install intrinsic toString observers only in debug (`2026-11-29`)

The user selects mode-dependent installation instead of a V8 engine patch.
Default/explicit prod leaves Function.prototype.toString and
Object.prototype.toString untouched; debug installs their existing observers
before any user code and once per generation. Preserve real results, exceptions,
cached debug aliases and user replacements. Private capture stop does not mean a
public transition to prod and does not dismantle existing observers. Installation
failures propagate on initial enable and reload under the context guard.

Direct Inspector probes verify native functions in prod and Proxy entries in
debug before/after load. New tests fail 8/12 on the old wheel; local Python 3.11
acceptance is 154 focused passed and **3673 passed, 2 skipped** full. Boundary and
artifact evidence: `docs/debug_only_to_string.md`. Cross-platform release remains
pending; Python JSValue printing is outside this change.

### Reuse V8's selected XHR constructor prototype (`2026-11-29`)

The user requests fixing the confirmed second `newTarget.prototype` read in XHR
construction. Add only XMLHttpRequest to the existing `info.This()->GetPrototype()`
path. Chrome 158 confirms single-read behavior, first-object selection, first-error
identity and non-object fallback to `Object.prototype`; preserve the native brand
and Upload identity. Leave request-method placeholders and other constructors in
their existing scope. New regressions fail 10/12 on the old wheel and pass 12/12
after repair; 183 existing focused tests and the full **3661 passed, 2 skipped**
suite pass on macOS arm64 / Python 3.11. Scope/reference/build evidence:
`docs/xhr_new_target.md`. Cross-platform release validation remains pending.

### Log API activity and iv8 values without added diagnosis (`2026-11-28`)

The user declines missing-API diagnosis and asks only to record APIs accessed or
called by JavaScript and print the current iv8 environment's values. Commit the
already validated constructor-mode work first (`c1a2ec8`), then simplify output.
Confirmed absent property reads display `undefined`; known method references
display `<Function>`. Existing API behavior, captured return values, exceptions
and safe native object-type labels remain intact. Unrecorded results must not be
invented as `undefined`. Withdraw the missing/unsupported classification proposal;
no new report API or diagnostic framework is part of this task. Scope and build
evidence: `docs/mode_output_values.md`.

### Configure logging only at Page construction (`2026-11-28`)

The user selects `with iv8.Page(mode="debug") as page:` and explicitly removes
`load(mode=...)`. Use a keyword-only constructor mode with quiet `"prod"` default;
accept only `"debug"` or `"prod"`, validating before native allocation. Mode stays
fixed across loads. Debug covers load scripts, eval and all pumps, including
before first load and failed scripts. Do not retain a load-mode compatibility
keyword or add a setter. Clean up a failed native logging initialization while
preserving its original exception. Migrate the offline runner and existing mode
tests; keep the native monitoring engine and M1 JSContext contract unchanged.

MacOS arm64 / Python 3.11 validation: 741 focused passed, 3646 passed / 2 skipped
full, and V8-free smoke 47 passed / 1 skipped. Scope, source hashes and artifact
evidence: `docs/page_constructor_mode.md`. Cross-platform release remains pending.

### Build the macOS Python 3.11 wheel first (`2026-11-28`)

The user confirms macOS arm64 / Python 3.11 as the first wheel to build and
validate. Use its own Python environment and build directory; additional ABI
targets follow that artifact. For a full release matrix, complete local macOS
lanes before dispatching Linux/Windows, preserving the existing platform order. The resulting Python 3.11.18 wheel from source `2a83885` passes 334 focused tests and 3608 passed, 2 skipped full; evidence is in `docs/mode_host_type_labels.md`.

### Show trusted native interface types in mode logs (`2026-11-28`)

The user requests clearer output than `<HostObject>`. Capture optional native
interface names from direct non-Proxy HostObject backings, preserving existing
summary-kind strings. The formatter renders values, arguments, results and
intrinsic receivers as `<HTMLDocument>`, `<Navigator>`, etc., and preserves
generic fallback for unknown objects. No user metadata getter, constructor/tag
lookup, Proxy unwrapping or property traversal is used. Type metadata holds no
JS handles and cannot keep collected objects alive.

Initial local wheel: 210 focused passed; full 3608 passed, 2 skipped. The combined
mode-only API removal and native labels were committed as `c1bcf74`. A fresh
macOS arm64 / Python 3.13.5 build of that source, reusing the pinned V8 monolith,
passes 334 focused tests and 3608 passed, 2 skipped full. Cross-platform release
validation remains pending. Scope/results: `docs/mode_host_type_labels.md`.

### Prioritize API observation and remove manual trace controls (`2026-11-28`)

The user defines the project focus as executing webpage JS to learn which APIs
it uses and which are missing. Mode is the intended simple logging entry point,
and the user explicitly requests deleting the start_access_trace-related manual
interface family. Remove the public start/stop/read/report methods and native
bindings, manual type/capacity controls and Page report aggregation without
compatibility aliases. Retain only the internal capture/format engine needed by
load(mode=debug/prod/None), with exception/guard/reload behavior unchanged.

Keep the offline scenario tool working through mode, consuming/redacting its
private batches with a tool aggregate limit distinct from native capacity.
Migrate native monitoring tests to test-only observers; preserve true behavior
checks rather than restoring removed methods through monkeypatches.
Local full suite: 3594 passed, 2 skipped; V8-free smoke: 11 passed, 1 skipped.
Cross-platform release validation for this removal is pending. The subsequent
user direction above withdraws the diagnosis proposal and keeps logs to API
activity and runtime values; broader API execution follows selected concrete
script needs. Contracts/results: `docs/mode_only_logging.md` and
`docs/mode_only_logging_report.md`.

### Restore ordinary hosted macOS CI without weakening platform gates (`2026-11-28`)

The user directs continuing the next queued step after release validation.
Replace macos-14/macOS13 labels with supported macos-15 arm64 and macos-15-intel;
retain required arm64 and supplementary/non-blocking Intel roles and Python
3.11–3.14. Select and assert actual interpreter architecture, and explicitly
build the V8-free mode. Quote the config-settings argument for PowerShell after
the first Windows attempt exposed argument splitting.

Final source c143dee / tree016b92d passes all 16 ordinary CI jobs (46104162652)
and V8 CI (46104162581, 83 audit/1375 gate/3604 passed,2 skipped). Before/after
master protection and rulesets match exactly; the required Linux V8 check is
unchanged. Runtime, tests and release workflows match d475309; no version tag,
PR merge or SDK deployment occurs. Details: `docs/ci_macos_runner_repair.md`.

### Complete fixed-source BOM-09/BOM-10 release validation (`2026-11-28`)

The user explicitly requests committing, pushing and release validation.
Commit 0e5c52a contains the bounded digest and virtual filesystem implementation;
d475309 adds explicit UTF-8 fixture reads for Windows. Final source d475309 /
564aafddd7d8bb2f33042f209b0564ae6fa403af passes local macOS arm64 Python
3.11–3.14 first, then hosted Linux/Windows: 12 selected lanes, each 1375 gate
passed; full Mac/Linux 3604 passed/2 skipped, Windows 3602 passed/4 skipped.
Runs Linux 46039694818, Windows 46039702056 and V8 CI 46037969479 are green.

Five hosted archives and all 12 wheels pass hash/CRC/RECORD/ABI/native/source/
license audit. Windows source comparison validates the exact delvewheel 1.13.3
bootstrap and bundled DLL, rejecting other facade differences; staged V8
license inventory is checked per platform against pinned source/build scripts.
Normal V8-free hosted macOS CI remains separately unverified: runner config
macos-14-arm64-us-default is unsupported and macos-13 had no runner at capture.
No workflow/protection change masks those states. No SDK replacement, PR merge
or version-tag publication. Evidence: `docs/bom_10_release_report.md`.

### Implement origin-partitioned Page memory storage (`2026-11-28`)

The user directs continuing after digest. Implement native StorageManager and
FileSystem handle interfaces using a Page-owned, origin-partitioned C++ tree,
without host filesystem access. Same-origin reload retains entries while old
JS wrappers invalidate; different origins/Pages isolate data; dispose clears it.
Canonicalization uses the existing bounded HTTP(S) URL parser.

Chrome 158 comparisons establish USVString/NUL path behavior, new wrappers for
the same root, identity after deletion/recreation, native descriptors, Promise
errors and iterator membership. Use weak wrapper ownership and an internal
File factory, immutable empty snapshots, deterministic metadata and sorted
snapshot enumeration. Writes/streams/move reject the explicit offline profile.
Full File/Blob browser shape and key algorithms are not silently expanded.

Fresh macOS arm64/Python 3.13 wheel: 96 focused passed; full 3604 passed,
2 skipped. Three new reference payloads reproduce exactly; all release entry
points share 46 focused modules. Twelve-lane release verification remains
pending; BOM-08 remains latest cross-platform verified and SDK is unchanged.
Contract/evidence: `docs/bom_10_storage.md`, `docs/bom_10_storage_report.md`.

### Implement BOM-10 native crypto and digest with a pinned C backend (`2026-11-27`)

The user directs continuing the next step after reference preparation. Select
TF-PSA-Crypto 1.1.2 and statically compile its unchanged portable SHA sources
(SHA-1/256/384/512) through an internal C-ABI adapter. Pin source URL/SHA-256,
verify cached archives and bundle the upstream license; V8-free builds omit it.

Install native Crypto/SubtleCrypto/CryptoKey metadata, secure-context gating,
digest and static supports; preserve random entropy while replacing historical
flat-object shape and error substitutes with captured Chrome behavior. Other
16 SubtleCrypto methods reject an explicit digest-only profile; full parameter
conversion, key operations and OPFS are not claimed. Native digest computes
synchronously without the GIL and settles a Promise whose reactions require
explicit Page pumping. Global SharedArrayBuffer exposure remains the existing
V8 profile difference.

Fresh local macOS arm64/Python 3.13 wheel: 144 focused passed, full 3577 passed
and 2 skipped. Backend vectors/archive-rejection checks and V8-free smoke pass.
Linux/Windows and other local Python release lanes remain pending. Evidence:
`docs/bom_10_digest_report.md`, `docs/bom_10_digest_backend.md`.

### Start BOM-10 with browser evidence and an explicit execution boundary (`2026-11-27`)

The user accepts the proposed first step: write the BOM-10 boundary and capture
real-browser references for `crypto.subtle` and `navigator.storage.getDirectory`.
This preparation stage adds no runtime implementation or dependencies. Six
Chrome `158.0.8127.88` receipts across secure/insecure/opaque contexts reproduce
exactly in fresh profiles; 19 offline reference/hash/vector tests pass.

The boundary separates inventory membership, native interface shape and working
operations. The next crypto slice is digest with SHA-1/256/384/512 after selecting
a maintained, pinned native backend. The proposed storage profile is Page-owned
origin-partitioned memory with same-origin reload retention, independent Pages
and disposal cleanup; those persistence choices are explicit offline policy, not
claims from the initial browser capture. Key algorithm families and writable
streams remain separately scoped work. Preserve BOM-09 as latest implemented
and BOM-08 as latest cross-platform verified until the appropriate release lanes
pass. See `docs/bom_10_crypto_storage.md` and `docs/bom_10_reference_report.md`.

### Implement BOM-09 related BOM surfaces and resolve review findings (`2026-11-27`)

After opening PR #35 for the release-verified `BOM-04..BOM-08` stack (`3cc59b3`),
the user directs completing the remaining 19 non-DOM BOM inventory members across
`performance`, `console`, `scheduler`, `crypto`, and `navigator.storage`. `BOM-09`
delivers the first 17 members (`performance` `22/22`, `console` `25/25`,
`scheduler` `2/2`) on `codex/bom-09-related-bom` with multi-pass review fixes
verified against headless Chrome `158.0.8127.88`: GIL-free `to_python_deep`
traversal, explicit `DataCloneError` vs user-getter error separation, weak-wrapper
`adopt_ephemeral_host_object` GC reclamation for `PerformanceEntry` hosts and
private-slot names/details, 6-level priority-ranked `Scheduler` + V8
continuation-preserved `yield()` attribution + immediate pending-task/signal
cleanup, transitive `TaskSignal` priority propagation, pre-initialized
`EventCounts Iterator` prototype, interface-keyed `web_method_length`, and
`value`-then-`done` `AbortSignal.any`/`TaskSignal.any` iterator unpacking. Local
macOS arm64 / Python 3.13 passes **3491 passed, 2 skipped** (`test/`) and **43
passed** (`tools/test_audit_move.py`). Cross-platform 12-lane release verification
remains pending with `BOM-10`; `BOM-08` (`3cc59b3`) remains the latest
cross-platform verified milestone and `BIND-01` remains the shared SDK.

### Complete BOM-04..BOM-08 with independent Codex review and 12-lane validation (`2026-11-26`)

The user requests completion of all 35 remaining `Navigator` APIs (`35/70 -> 70/70`
secure) plus the three missing `when` methods on `navigator.connection`,
`screen.orientation`, and `visualViewport`, using native C++ bindings and
deterministic fresh-headless-Chrome offline profile behavior (no host OS/device/
network side effects), with independent OpenAI Codex CLI code review after each
batch (`BOM-04`..`BOM-08`). Every Codex technical finding across all batches is
verified against headless Chrome `158.0.8127.88`, fixed with regression tests,
and committed separately (`4a68fbf`, `7c88322`, `538a31d`, `3e8c198`, `3cc59b3`).
Local macOS arm64 Python 3.11–3.14 wheels are built and validated first, followed
by hosted Linux x64 (`45835448535`) and Windows x64 (`45835458516`) plus push
V8 CI (`45835443187`) on fixed runtime `3cc59b3` / tree `0fe758ea`. Every lane
passes the **42-module / 1257-test gate**; full Mac/Linux report **3483 passed,
2 skipped** and Windows **3481 passed, 4 skipped**. Five hosted ZIPs and all 12
wheels are verified in `docs/bom_08_release_report.md`; shared SDK deployment
remains `BIND-01`.

### Finish the BOM-03 release matrix on resume (`2026-11-21`)

The user resumes BOM-03 work after its code, local Mac matrix and source CI are
complete. Verify those fixed-source receipts and retain the validated Mac wheels;
then dispatch the remaining Linux/Windows Python 3.11–3.14 release matrices on
4cbab17. Do not rebuild Mac solely due to resumption. Record actual lane counts,
checkouts, cache/build outcomes and downloaded artifact hashes before marking
release validation complete. PR #34 remains stacked on unmerged PR #33; this
step does not imply either PR merge, shared SDK deployment or version tagging.
Evidence: `docs/bom_03_release_report.md`. Both hosted runs pass first attempt;
each gate is 1225, full Mac/Linux 3451/2 and Windows 3449/4. Five hosted ZIPs
and all 12 wheels are verified. PR #34 becomes ready for review; PRs remain
unmerged and shared deployment/version publication is unchanged by this task.

### Resume with the next bounded BOM family (`2026-11-20`)

The user resumes work after the saved pause. BOM-02 is already implemented and
validated; PR #33 has a green required V8 check and no submitted reviews/threads,
so it is marked ready for review. Runtime binaries are retained. The next bounded
family is selected from the existing BOM queue: native legacy quota aliases and
callback behavior, including only the DOMError dependency actually required by
Chrome. The user was offered alternate priorities while read-only work continued;
the existing BOM queue supplies the default scope.

Chrome confirms both aliases share one object, a private quota interface and a
public constructible DOMError. The boundary is updated before implementation;
the old persistent-shim nonzero failure, Promise-job timing and flat shape are
superseded. Numeric/string conversions reuse the active vibrate primitive path,
preserving user exceptions and existing generated-error profile limits. Mac
wheels are validated first; release/installation remain distinct statuses.
Boundary and evidence: `docs/bom_03_legacy_quota.md` /
`docs/bom_03_legacy_quota_report.md`. PR #33 is not merged by this continuation.
Local Mac Python 3.11–3.14 acceptance passes 1225 gate tests and 3451/2 full
each (118 new cases); all four wheels and 442 source inputs are verified. The
five offline scenarios preserve their prior execution outcomes. The full
Linux/Windows release matrix and shared SDK installation remain pending.

### Continue BOM-02 after offline baseline validation (`2026-11-19`)

The user approves the proposed Navigator related-app/vibration batch. Five
pinned offline baseline scenarios execute with the accepted BOM-01 Mac wheel:
History/EPUB pass, two negative controls match, and Jetstar completes all stages
while its old expected NotSupportedError is stale. This is zero new execution
blockers, not a server acceptance result. Original inputs are unchanged.
PR #32 is merged at expected head 520fb4d after its required V8 checks pass;
merge commit is 090c604e855af0e6938c1680a2bde2234e78f11f.

BOM-02 preserves native shape, security exposure, precise argument conversion
and user-origin observation. Related-app result delivery uses the existing
host task queue with a private non-user-cancelable entry; microtasks finish
before delivery. No new Python API or device/network backend is introduced.
Boundary: `docs/bom_02_navigator.md`. Local Mac 3.11–3.14 validation completed
before hosted dispatch. Final 190 new tests and 1107 gate tests pass; each of the four
Mac and four Linux lanes reports 3333/2, Windows each 3331/4. Runtime commit 1dff793
and Windows checkout fix d97412d have identical canonical code/test/build inputs;
Windows initially failed two raw probe hashes after CRLF conversion and is
corrected with scoped .gitattributes. All 12 wheels are collected and verified.
BOM-02 draft PR #33 retains explicit diagnostic-text profile limits; no shared
SDK or version publication is performed. Evidence: `docs/bom_02_release_report.md`.

### Validate macOS wheels before other release platforms (`2026-11-17`)

The user requires future builds to prioritize macOS wheels. Both recent hosted
macOS attempts failed during runner acquisition, with zero source/build/test
steps and explicit arm64 capacity annotations. Build and validate the four
Python 3.11–3.14 wheels first in the existing local arm64 environments, then
dispatch Linux/Windows. Hosted macOS remains supplementary while capacity is
unreliable; distinguish its result from local validation. Keep fixed-source,
matching pinned V8, isolated installed-wheel gate/full-suite and artifact-hash
checks. This changes execution order, not platform requirements or SDK deployment.
Evidence: `docs/bom_01_release_report.md`. Fixed source 6839c9a passes
917 gate tests in every lane; full Linux/local Mac is 3143/2, Windows 3141/4.
Five hosted artifact ZIPs and all 12 wheels are collected and verified.

### Submit BOM-01 and build V8-linked release wheels (`2026-11-17`)

The user requests PR submission and V8 builds after local BOM-01 acceptance.
Update the existing PR #32 and validate one fixed source across Linux/Windows/
macOS, Python 3.11–3.14. Reuse matching pinned engine caches and rebuild native
extensions/wheels; record cache outcomes distinctly from real engine builds.
Preserve source-pinned temporary macOS helper restoration and record any runner
capacity failures without treating them as green. No merge, tag publication or
shared SDK installation is implied. Evidence: `docs/bom_01_release_report.md`.

### Prioritize BOM completion and defer iterator monitoring (`2026-11-17`)

The user explicitly places further Symbol.iterator monitoring on hold and selects
BOM environment completion next. Follow the existing BOM-first queue: retain
Window/Location/History behavior, extend low-dependency Navigator capabilities
and existing BOM subobjects before device/service subsystems or further DOM
work. BOM-01 selects getGamepads, Scheduling.isInputPending and the
connection/orientation/viewport event foundations against a new Chrome reference.
No trusted input, real device control, network execution or M1 expansion is
implied. Boundary: `docs/bom_01_capabilities.md`; local verification and remaining
coverage are tracked in `docs/bom_01_capabilities_report.md`. Local CPython3.11
installed-wheel acceptance passes 94 new tests, the 917-test combined gate, and
3143 passed / 2 skipped full suite. The later submission/build decision above
records commit 6839c9a, PR #32 and Linux/Windows hosted plus local Mac validation;
shared deployment remains unchanged.

### Observe existing runtime-defined Symbol.toStringTag values (`2026-11-17`)

The user selects direct and Reflect.get tag-read monitoring before iterator work.
Use native data callbacks at all existing definition sites; preserve values,
flags, owners and key order rather than adding missing tags or browser APIs.
Canonical member plus member_kind="symbol" distinguishes Symbols from strings.
CSS delegates the tag key once using a captured Symbol. Object stringification
uses runtime scope for original data reads; safe descriptor/engine metadata
preserves JS and native-bound user reentry. Unknown dynamic handler metadata is
conservative and can retain extra GETs without re-running a getter/trap.
Language intrinsics, missing/user Symbol paths and iterator work stay separate.
Fresh CP311 acceptance: 34 new cases, 167 focused, 823 gate and 3049 passed /
2 skipped full. Update PR #32 without full-release or SDK-replacement claims.
Boundary/report: `docs/symbol_to_string_tag_monitoring.md` /
`docs/symbol_to_string_tag_monitoring_report.md`.

### Make intrinsic stringifier receivers explicit in logs (`2026-11-17`)

The user identifies ambiguous toString text and approves receiver metadata.
Capture raw receiver_summary before internal observer mapping and receiver_label
only from a direct native HostObject's C++ trace_label. Do not read JS
name/constructor/tag, unwrap user Proxies or introduce receiver IDs. Keep this
separate from actual extra-argument counts. Text normalizes .call(this,...),
quotes unsafe native labels and preserves the old view when fields are absent.
Original algorithms, throws and diagnostic safety remain unchanged. Fresh CP311
installed-wheel acceptance: 41 new cases, 133 focused, 789 gate and
3015 passed / 2 skipped full suite. Update PR #32 without a full release or SDK
replacement claim. Boundary/report: `docs/to_string_monitoring.md` /
`docs/to_string_receivers_report.md`.

### Observe intrinsic method/object stringification calls (`2026-11-17`)

The user explicitly requests Function.prototype.toString and
Object.prototype.toString detection monitoring. Install native Proxy apply
observers before user scripts; preserve raw null/undefined/primitive receivers
and delegate original V8 algorithms. Only two internal observers map to their
original targets during function-source generation; user Proxies stay untouched.
Reuse host_object CALL schema with actual extra arguments and safe completion,
fixed owner tokens and user accessor provenance. No M9 watch API is added.
Inspector Proxy internals/pristine cross-Realm transparency remain explicit
limits, not an unchanged builtin-kind claim. Local CPython3.11 installed-wheel
acceptance: 35 new cases, 748 focused and 2974 passed / 2 skipped full suite.
Update PR #32; full release/deployment stays separate. Boundary/report:
`docs/to_string_monitoring.md` / `docs/to_string_monitoring_report.md`.

### Retain complete logged string values and argument lists (`2026-11-16`)

The user reports truncated script.src URLs. Remove the native 64-byte preview,
4096-byte omission and eight-argument caps for captured API values. Preserve full
summaries through the script/bootstrap bridge. New reports carry
`coverage.string_capture="full"` to distinguish actual trailing ellipses from
ambiguous saved legacy previews; absent-marker reports keep old formatting.
Objects stay type-only without extra property reads; exception diagnostics and
event limits remain separate. Local acceptance: six new cases, 154 focused,
713 release gate and 2939 passed / 2 skipped full. Update PR #32 without SDK
installation or a full release claim. Boundary/evidence: `docs/access_trace_text.md`
and `docs/full_trace_values_report.md`.

### Add XHR native shape and monitoring with an inert send (`2026-11-16`)

The user selects XMLHttpRequest interface shape and monitoring only and asks for
send to print its parameters. Implement native request/upload EventTargets and
eager browser-derived interface surfaces; request methods are explicit no-ops,
not an HTTP backend or state machine. Debug uses existing safe CALL summaries;
prod stays silent. Preserve native identities, receiver checks and config/user
coercion tracing. Secure-only extra methods follow the captured browser origin
profile. Local acceptance: 62 new tests, 643 focused and 2933 passed / 2 skipped
full suite. Update PR #32; full release and shared SDK deployment remain separate.
Boundary/report: `docs/xml_http_request_shape.md` /
`docs/xml_http_request_shape_report.md`.

### Observe existing MutationRecord returned fields (`2026-11-16`)

The next strict-use slice monitors the nine existing plain-object MutationRecord
fields with native data hooks, not a new MutationRecord interface or constructor.
Perform original Set once before diagnostic own-data inspection; retain actual
values/flags and inherited setter/error behavior. One generation token covers
each record, including records cached before tracing. Materialization stays
runtime-origin, user callbacks stay observable, and arrays keep current behavior.
Local acceptance is 23 new cases, 581 focused and full 2871 passed / 2 skipped.
The pre-existing ignored-Maybe error asymmetry is recorded, not silently fixed.
Update PR #32; full release verification and SDK installation remain separate.
Scope and evidence: `docs/mutation_record_monitoring.md` /
`docs/mutation_record_monitoring_report.md`.

### Trace shared prototype references and native receiver rejections (`2026-11-16`)

The user requests the next two concrete monitoring gaps be repaired. At generic
interface lazy registration, reuse native data callbacks while preserving exact
function objects and descriptors. Return canonical functions in the instance
interceptor to preserve its METHOD/CALL folding without prototype duplicates.
Known binding owners give failed native entries stable identity; brand errors
retain their original message/side effects and do not coerce arguments. Own
Location/Document owners are generation-owned native pointers; receiver dispatch
never uses those diagnostic owners. Local acceptance is 36 new cases, 558 focused
and full 2848 passed / 2 skipped. Update PR #32; full release verification and
SDK replacement remain separate. Scope: `docs/generic_binding_monitoring.md` /
`docs/generic_binding_monitoring_report.md`.

### Validate origin filtering with local macOS fallback (`2026-11-16`)

Source `4c777f78` / tree `6184c309a03437de7bb13774a0bdf8008ba198cf`
passes Linux and Windows hosted Python 3.11–3.14 builds: 522 focused each,
full Linux 2812/2 and Windows 2810/4. GitHub's macOS arm64 capacity failure
prevented its runner from executing any source, so the same four-version gate
and full suite are built/run locally (each 522 focused and 2812/2). These are
local fallback validations, not successful hosted macOS jobs; keep `aa72e50`
as the last fully hosted release matrix. All 12 wheels are collected/verified,
helper workflow restored with original bytes, and shared SDK remains untouched.
Exact source/run/artifact/local/failure evidence: `docs/access_trace_origins_report.md`.

### Record user API use while excluding runtime housekeeping (`2026-11-16`)

The user approves native origin filtering: empty debug loads must be silent,
location.href eval has exactly three gets, and lifecycle callbacks retain user
API accesses. Exclude setup, synthetic events and state maintenance before store
accounting. Native entries start runtime implementation scopes after recording;
explicit invocation/conversion scopes retain native-bound user callbacks that
engine stack depth cannot distinguish. Trusted script IDs, bridge token restore,
receiver-preserving CSS forwarding and non-executing descriptor checks protect
nested accessors and exceptions. Local acceptance is 522 focused and full
2812 passed / 2 skipped, including 40 origin cases. Update the existing PR #32;
retain the previous release as verified until the new matrix finishes. Scope,
raw/manual changes and evidence: `docs/access_trace_origins.md` /
`docs/access_trace_origins_report.md`. Other API coverage gaps and shared SDK
replacement remain separate.

### Verify the PR #32 monitoring candidate across all release lanes (`2026-11-16`)

Fixed source `aa72e50` / tree `3f07dc72a09b78f97f74924ecd3f15b2cb0624cd`
passes all 12 Python 3.11–3.14 release lanes: 482 focused each, full
Linux/macOS 2772 passed / 2 skipped and Windows 2770 passed / 4 skipped.
The V8 pin/cache keys and branch protection are unchanged; matching engine
monoliths are reused and host wheels rebuilt. All nine artifact archives and
12 wheels are downloaded and digest/CRC/tag verified. The macOS source-pinned
helper is restored in `5baaf744` and original bytes verified by a fresh read.
This verifies the delivered candidate, not complete browser API observation:
the strict-use audit gaps remain open. PR stays unmerged, no tag is published,
and shared SDK deployment remains BIND-01. Exact source/run/artifact evidence:
`docs/monitoring_release_report.md`.

### Submit the monitoring candidate and build V8-linked wheels (`2026-11-16`)

The user requests a PR and V8 build for this version. Include the already-tested
ENV-MON-01 native expansion and History entry fix with the Python debug/prod
convenience. All three installed-wheel gates now include the same 23 modules /
482 tests; the full suite remains required in each release lane. Keep the V8 pin
and cache keys unchanged, reuse matching monoliths, and rebuild extensions and
wheels. Build-source pins, macOS helper restoration and actual results belong in
`docs/monitoring_release_report.md`. PR submission/building does not authorize
merging, version-tag publication or shared SDK replacement, and does not close
the independently reproduced API coverage gaps.

### Configure automatic API logs through Page.load mode (`2026-11-16`)

The user requests `mode="debug"` to monitor and `mode="prod"` to disable
monitoring, without manual start/read calls. Add a keyword-only mode on the
Python Page facade. Debug starts an unfiltered session after native setup and
before user scripts, emits readable stdout at execution boundaries, and drains
its buffer. Its per-call ceiling is `sys.maxsize`; prod stops/clears access
tracing. Omission preserves existing manual control and an active debug mode.
Separate watch/Inspector/console settings are not changed by this parameter.

A per-Page nonblocking execution guard includes automatic output, full load
transitions and trace controls/reads, preventing another thread from consuming
an unfinished native completion. Ordinary output errors preserve JS results and
errors; Python interrupts keep their normal control behavior. This usability
change does not close the API coverage audit's prototype, receiver-validation,
symbol/query or returned-object gaps. Scope and current local evidence:
`docs/page_monitoring_modes.md` / `docs/page_monitoring_modes_report.md`.
Release verification and shared SDK replacement remain separate.

### Trace the reported window.history parent read (`2026-11-15`)

The user's direct History read returned a JSValue but no log because the global
native getter bypassed tracing, while History member getters/calls were already
traced. Add the existing Window get/completion helpers to that getter and protect
the exact stop/text flow, parent/child attribution, filter, brand and lifecycle
behavior. The event uses object_type window; child accesses keep type history.
This is a local follow-up to the combined release, without SDK replacement or
an automatic full release matrix. It is scoped to the reported History entry;
other unmapped old global bindings remain separate work. Evidence and status:
`docs/history_entry_monitoring.md`.

### Submit and verify the combined V8-linked build (`2026-11-15`)

The user requests code submission and a V8 build after WIN-MON-01. Push the
combined PRES-01/PRES-02/PRES-03/monitoring stack through PR #31 and verify all
three platform release matrices. Source `40d1c1f` extends the release-focused
gate to 257 tests without changing the pinned engine/build scripts. All 12
Python 3.11–3.14 lanes pass: Linux/macOS 2547 passed/2 skipped, Windows 2545
passed/4 skipped, each after 257 focused passes. Reuse matching V8 15.0.245.19
caches and rebuild the extension/wheels; do not describe cache restoration as a
new engine compilation. macOS uses a temporary source-pinned helper, restored
by SHA guard after all five actual checkouts are verified. Existing branch
protection is unchanged. Shared SDK installation and version-tag publication
are outside this request. Source/run/artifact records:
`docs/bom_release_report.md`.

### Close monitoring gaps before extending the BOM surface (`2026-11-15`)

After a read-only audit demonstrated partial monitoring of PRES-03, the user
explicitly requests closing those gaps first. WIN-MON-01 observes all 49 mapped
global reads and currently supported writes, all 22 callable global entries in
both watch and structured channels, and scoped native shell methods/accessors.
Use pinned-V8 native data properties to retain data descriptors and exact stored
function values instead of JS wrappers/Proxy or changed function kinds. Property
and call completion summaries preserve values, coercions and original errors.
Keep watch_apis call-only and distinguish returned Promises from settlement.
Record native-entry limits rather than claiming arbitrary JS object interception.

The 14 pinned-V8 data-semantics checks, 56 new actual-log tests, 550 focused
checks and full local macOS arm64/Python 3.13 suite pass (2547 passed/2 skipped).
All 127 current native shell methods emit watch hits and completed call events in
a bounded sweep. API membership is unchanged from PRES-03. Release verification
stays pending; the shared BIND-01 SDK remains unchanged. Boundary/report/ledger:
`docs/window_monitoring.md` / `docs/window_monitoring_report.md` /
`docs/window_monitoring_coverage.json`.

### Complete ordinary Window presence before backend fidelity (`2026-11-15`)

The user requests simple Window API completion and explicitly confirms the 49
missing ordinary members, excluding 821 missing global interface entries.
PRES-03 exposes the observed types, native names/arities/function kinds, flags
and constants, and reserves canonical private interface prototypes for object
shells. Namespace objects use their reference Object.prototype relationship.
Reused rAF scheduling, current window.event and bounded reportError delivery
work; missing subsystems fail explicitly or retain declared profile no-ops.
This authorizes re-exposing Window.open as a named non-constructable native
operation with NotSupportedError, superseding the old absence expectation for
this local candidate. It does not recreate the earlier anonymous/constructable
callback or implement a browsing context.

All 49 names are added without removing prior names or publishing any of the
821 excluded interface entries. Local checks pass 526 focused and 28 profile/
trace guards; full macOS arm64/Python 3.13 is 2491 passed/2 skipped. Old absent
chrome/trustedTypes/open guards are updated to the newly approved surface; the
open metadata comparison now passes instead of xfail. Lifecycle tracing uses
normal capacity, retaining internal installation records and separate bounded-
buffer tests. Keep release verification pending and shared BIND-01 unchanged.
Boundary/report/ledger: `docs/presence_03_window.md` /
`docs/presence_03_report.md` / `docs/presence_03_api_delta.json`.

### Prioritize BOM objects before further DOM/Web-data work (`2026-11-15`)

The user explicitly selected Window, Location, Navigator and History as the
priority and deferred further node operations. This supersedes the post-PRES-02
recommendation to start the Web-data batch. Preserve completed DOM work, but
select subsequent batches from missing ordinary Window APIs, low-dependency
Navigator capabilities and related BOM objects. Location/History names are
already complete in the fixed inventory; keep their existing state/URL behavior
and named-access regressions protected. Window-global constructor exposure is
not itself a BOM classification. Retain browser-derived native prototypes,
configuration consistency, bounded behavior and the lean local-acceptance cadence.
This is a queue change, not approval for arbitrary networking/device/real
navigation subsystems. Current counts and execution order:
`docs/bom_coverage_plan.md`.

### Build live DOM reflection on shared state and document ownership (`2026-11-15`)

The user approved the DOM logic/reflection batch after PRES-01. PRES-02 keeps
existing null-namespace id/class/raw attribute storage canonical, with live
DOMStringMap/NamedNodeMap/Attr views and separate canonical records for namespaced
attributes. Native defining prototypes remain shared; Attr inherits Node without
being miscast as the native NodeHost storage type. Namespace metadata participates
in cloning, equality, attribute observation and serialization.

Within one context, adoption transfers native node ownership and existing JS
wrappers, handlers/listeners and cached live views to the receiving Document.
Owner forwarding and borrowed observer registrations preserve pending-record
identity and observations across repeated moves. Imports create independent
clones without copied listeners. The existing bounded HTML parser supplies inert
DOMParser text/html documents; XML MIME types explicitly fail as unsupported and
XMLSerializer remains later work. These additions do not add networking, script
execution during parsing or a new context/engine.

Local acceptance passes 489 focused/1 xfailed and full 2454 passed/2 skipped/
1 xfailed on macOS arm64/Python 3.13. Keep release verification pending and the
shared BIND-01 SDK unchanged. Boundary/report: `docs/presence_02_dom.md` /
`docs/presence_02_report.md`. Next coverage candidates are offline Web data objects.

### Fill the first BOM/event batch with shared prototypes (`2026-11-15`)

The user approved filling the measured API gaps while reserving the prototype
chain implementation. PRES-01 uses the existing per-context interface registry,
native shared prototype members and per-generation HostObject ownership for
NavigatorUAData, UserActivation and DOMStringList. Bind the actual Event/UIEvent
constructors into that same registry and establish Event → UIEvent →
Mouse/Keyboard/Focus inheritance now. Reference handler names use shared stores
and their defining interface prototypes. Avoid per-instance placeholder methods
that would require rebuilding the object model later. UserActivation stays
inactive without trusted input; ancestorOrigins is empty in the current
top-level model. UI/profiler Console operations have no backend and remain
explicit no-ops.

Use focused tests plus one full local real-V8 suite for a development batch.
Keep PRES-01 locally accepted/release-pending separate from the latest verified
BIND-01 release; do not automatically run all release lanes or replace the
shared SDK. Boundary/report: `docs/presence_01_bom_events.md` /
`docs/presence_01_report.md`. Next coverage batch is DOM logic/reflection.

### Prioritize API coverage before detailed browser likeness (`2026-11-15`)

The user requested a measured missing-API inventory for Window, Location,
Document, Navigator and related objects, and set presence/coverage ahead of
further likeness work. Inventory existing exposure against a versioned real
browser; distinguish missing names, exposed unsupported/no-op paths and bounded
working implementations. Choose functional API-family batches before spending
another slice on name/length/prototype polishing. Preserve established working
capabilities and record fidelity gaps for a later pass. Measurements and proposed
batches are in `docs/dom_bom_gaps.md` / `docs/browser_api_inventory.json`.
This is an inventory/direction change, not authorization to create arbitrary
success stubs or expand network/rendering/device execution contracts.

### Complete candidate metadata and verify shared deployment (`2026-11-15`)

The user authorized the remaining candidate binding audit/port, preserving the
combined History/named gates, followed by a backed-up shared SDK update and
offline EPUB acceptance. Confirm each remaining path with immutable old and
fresh browser metadata; reuse the native method factory and retain Event
constructors. Do not turn metadata parity into a claim of receiver/coercion or
full browser equivalence. Existing delegate limitations remain explicit gaps.
Verify 12 release lanes before installing and record actual old/new native,
wheel/package metadata and rollback identity. Boundary and receipts:
`docs/native_binding_restore.md` / `docs/native_binding_restore_report.md`.
Source `f015745` subsequently passes all 12 release lanes and the shared SDK
upgrade/combined offline acceptance. Mainline integration is PR #30.

### Restore named access before further runtime work (`2026-11-15`)

The user prioritized porting the existing Epub Window/form named-access patch
to the current mainline modules, preserving History, incorporating its browser
fixture/regressions into release acceptance and building combined wheels.
Keep native ownership/generation boundaries and existing form-control scope.
Separate the prior candidate's unrelated callback-metadata changes. Every
platform release must run History/named focused checks before the full suite;
record source/tree/binary identity rather than trusting the unchanged package
version. Source `374c81b` passes all 12 release lanes and is integrated through
PR #29; source/tree/run/artifact and helper restoration evidence is in
`docs/named_access_restore_report.md`. The separate candidate callback metadata
diff remains outside this named-access repair.

### Caller configuration before speculative runtime repair (`2026-11-14`)

After offline diagnostics, the user identified HTTP/Page input consistency as
the next task. Audit actual callers and installed client versions, derive HTTP
identity and Page environment from one configuration, and reject contradictory
per-request overrides. Pin an explicitly supported curl profile rather than a
moving alias. Preserve old browser captures and keep SDK/community evidence
separate. Apply only offline-verified caller edits with backups/SHA guards; send
no live requests. Configuration equality does not establish TLS equivalence,
Cookie state agreement or a server-pass root cause. Native browser repairs
require their own observed mismatch and boundary. Local implementation and
receipts: `docs/request_configuration.md` / `docs/request_configuration_report.md`.

### Offline diagnostics before further runtime expansion (`2026-11-14`)

The user selected unified offline scenario regression and environment consistency
diagnostics as the immediate task. Implement them as repository utilities under
`tools/`, reusing Page resource maps, explicit pumps, asynchronous errors and
trace aggregation. Keep public Python/native contracts unchanged. Pin local
inputs and actual SDK bytes, isolate each run, bound work and redact application
values. Treat expected regression, successful execution, configuration checks
and server acceptance as separate verdicts. Browser/transport metadata remains
declared evidence; the offline tool makes no requests. Usage and boundary:
`docs/offline_scenarios.md`; verification: `docs/offline_scenarios_report.md`.
The current runtime follow-up stays Navigator/profile/permissions; M11-53 stays
the next numbered feature. No approval of time/network/Realm/graphics expansion
is implied, and stage 4 stays held.

### 1. Start from a narrow V8 kernel, not a full browser

- Original baseline is M1: `JSContext`, evaluation, conversion, exceptions,
  disposal, isolation.
- Browser APIs were intentionally excluded from the first contract.
- This remains important historical context even though implementation later grew.

### 2. Use one isolate per `JSContext`

- Preserve isolation and avoid a shared global JS runtime.
- Keep process-wide V8 initialization separate from context-owned resources.

### 3. Keep pybind11 bindings thin

- Native runtime logic belongs in dedicated C++ modules.
- Binding code should remain a narrow facade.

### 4. Build against a pinned V8 revision

- Never float against V8 `master` by default.
- Pinned V8 metadata is distinct from the Python package version.

### 5. Project evolved beyond M1 in layered form

- The repository did not stop at pure embedding.
- Later milestones added a layered `Page` runtime and then monitoring/devtools
  features.
- The right mental model is:
  - M1 core
  - first-layer hosted runtime (`Page`, DOM/forms/scripts/URL subset)
  - second-layer monitoring / Inspector attach

### 6. Linux release-first strategy was chosen

- Repository docs record Strategy A as selected.
- Linux wheels are the primary released/distributable target.
- Windows/macOS are not the main release baseline unless updated later.

## Context Recovery Decisions After Repo Migration

### 7. The repository itself must become the source of resume context

Because prior chat history was lost during machine migration, future continuity
must rely on repo-carried context rather than external conversation state.

Action taken:

- added `CLAUDE.md` as agent entrypoint;
- added `docs/current_status.md`;
- added `docs/next_tasks.md`;
- added this `docs/decision_log.md`;
- added `docs/dev_setup.md`.

### 8. Current implementation stage is recorded as M10-2

As of `2026-08-06`, the latest landed milestone at `HEAD` was treated as `M10-2`.

This decision exists so future sessions do not restart from outdated M1-only
assumptions. **Superseded:** the M11 compatibility line has since advanced through
`M11-4`; use `docs/current_status.md` for the current stage rather than this
historical entry.

### 9. Layering is reconciled by an index, not by rewriting the M1 documents

Decided `2026-08-06` while executing `next_tasks.md` Priority 1.

The M1-era documents (`api_contract.md`, `architecture.md`, `implementation_plan.md`,
`test_plan.md`) are **kept as written** and given scope notes, rather than being
edited to describe the current runtime. Reasons:

- `api_contract.md` is a frozen contract and `architecture.md` is still the source of
  truth for ownership/lifecycle — rewriting either would destroy a real boundary;
- the later milestones each already froze their own boundary in a summary document,
  so the missing piece was navigation, not content;
- the M1 documents' historical value (why the kernel is narrow) is worth preserving.

The navigation piece is `docs/runtime_surface.md`. It is explicitly an **index, not a
contract**: it maps the surface and links to the authoritative per-milestone
boundaries, and must not be treated as freezing behavior. This deliberately leaves
Pending Decision B (a unified `Page` contract) open.

### 10. Post-M10 work is compatibility-first, not ad hoc feature growth

Decided `2026-08-06`.

After `M10-2`, the repository's main forward-looking goal is no longer framed as
"continue adding whichever hosted-runtime feature seems most convenient next".
Instead, it is framed as:

> gradually reproduce the community-edition capability surface of
> `HanZzzzz000/iv8`, then extend beyond it deliberately.

Consequences of this decision:

- the next milestone line is `M11`, not an unbounded continuation of `M10`;
- `M11` starts with compatibility planning and gap ranking before new runtime code;
- future implementation slices should be justified as compatibility moves or as
  clearly-labeled enhancements beyond that compatibility baseline.

The planning artifact for this decision is `docs/m11_compatibility_plan.md`.

### 11. M11-5 delivered `MutationObserver` without a new pump

Decided/verified `2026-10-28`.

`M11-5` implements the JS global `MutationObserver` on the existing
`Page.run_jobs()` microtask checkpoint. It deliberately adds no Python API, no
fifth pump, no `MutationRecord` global, no `id` / `className` property setters,
and no cross-generation observer state. Records cover `childList` and
`attributes` (with `subtree` / `attributeOldValue` / `attributeFilter`);
`characterData` is accepted but inert because the DOM is element-only. (M11-48
later activated `characterData` for real Text/Comment nodes; see entry 45.) The
missing `id` / `className` setters were later added by M11-12; those writes now
queue the same attribute records as `setAttribute`.

Real-V8 verification on Linux run `40632597636` and Windows run `40632601387`
(commit `4fa6469`): all eight wheel lanes reported `1265 passed, 2 skipped`.
Two post-implementation fixes were required — `ab1d507` restored the V8 15.0
`ExternalPointerTypeTag` argument on `External::New` / `External::Value`, and
`4fa6469` corrected the tests to set ids through `setAttribute`. See
`docs/m11_5_mutation_observer.md` and `docs/m11_5_report.md`.

### 12. M11-6..M11-10 verified as one five-slice batch

Decided/verified `2026-10-28`.

To amortize the cold V8 build, M11-6 (event subclasses), M11-7 (Web Storage),
M11-8 (Blob/File/FileReader), M11-9 (event cancellation), and M11-10
(classList/toggleAttribute) were developed and committed on one branch
(`m11-6-event-subclasses`). The first run cold-built V8 and saved the branch
cache; the final commit `35c85fe` was then verified with cached runs: Linux
`40661574145`, Windows `40661580891`, each wheel lane `1352 passed, 2 skipped`.
All five new test files ran. Contract guards that had frozen the old surface
were refreshed as part of the batch.

### 13. M11-11 delivered event capture and listener options

Decided/verified `2026-10-28`.

The event model now has a capturing phase (window → document → ancestors),
`eventPhase` 0/1/2/3, and `capture` / `once` / `passive` listener options, with
`(type, callback, capture)` add/remove identity. Capture runs even for
non-bubbling events; `once` removes before invocation and `passive` suppresses
`preventDefault` for that listener. Verified on Linux `40683001239` and Windows
`40683010032` (commit `a269aa9`), each wheel lane `1370 passed, 2 skipped`.

### 14. M11-12..M11-17 verified as one six-slice DOM/web batch

Decided/verified `2026-10-28`.

The batch (element attribute API, tree editing, cloneNode/equality,
`URL.searchParams` snapshot, select extension, nested environment +
`get_defaults()`) was verified on real V8 at commit `8d606e9`: Linux
`40695004440`, Windows `40695029530`, each wheel lane `1378 passed, 2 skipped`.
The first attempt at `0c47ecb` built every wheel but failed 15 historical
frozen-surface guards; refreshing those guards in `8d606e9` was the only
change needed. The full suite collects 1380 items (1370 previous + 8 batch
tests).

### 15. M11-18 delivered form-control attribute reflection

Decided/verified `2026-10-28`.

M11-18 adds a minimal reflected surface: input `type` / `disabled` /
`readOnly` / `placeholder`, button `type` / `disabled`, `form.encoding` (an
alias of the existing `.enctype` runtime slot), and `option.label` / read-only
`index`. Reflected writes are real attribute writes and feed the existing
MutationObserver attribute hooks; `form.encoding` changes only the runtime
slot. No Python API, validation, or form-submission behavior was added.

Verified on real V8 at commit `08350ce`: Linux `40698705892`, Windows
`40698728631`, each wheel lane `1386 passed, 2 skipped`. The first verification
run was green. The affected historical form guards were refreshed in the same
change. See `docs/m11_18_form_control_reflection.md` and
`docs/m11_18_report.md`.

### 16. M11-19..M11-23 verified as one five-slice DOM/form batch

Decided/verified `2026-10-28`.

The batch adds multi-token class queries and element-level
`getElementsByClassName`; `document.getElementsByName`; extended form reflection;
select `length` / `item` / `namedItem`; and deterministic document metadata
including `hasFocus()`. All five are JS-side only and add no architecture
surface. Boundary: `docs/m11_19_23_dom_form_batch.md`.

Verified on real V8 at commit `999c851`: Linux `40704330688`, Windows
`40704362549`, each wheel lane `1412 passed, 2 skipped`. The first attempt
(`9f3e459`) failed one historical element-query guard; refreshing it in
`999c851` was the only change needed. The full suite collects 1414 items
(1388 previous + 26 batch tests). See `docs/m11_19_23_report.md`.

### 17. M11-24..M11-28 verified as one host environment / console batch

Decided/verified `2026-10-28`.

The batch extends the configurable environment with navigator metadata and
identity fields, screen color/pixel depth, and outer window geometry, then adds
deterministic console methods. The flat environment grows from 11 to 27 keys;
existing keys/defaults are unchanged and no new Python method or setter exists.

Verified on real V8 at commit `a00e140`: Linux `40711526339`, Windows
`40711548915`, each wheel lane `1474 passed, 2 skipped`. The first attempt
(`f857d03`) failed one fresh-array test, fixed in `a00e140`. The full suite
collects 1476 items (1414 previous + 62 from the extended environment matrix
and 22 new tests). See `docs/m11_24_28_report.md`.

### 18. M11-29 delivered the deterministic event-loop facade

Decided/verified `2026-10-29`.

M11-29 adds `Page.tick()`, `advance(ms, max_steps)`, `run_until_idle(max_steps)`
and the read-only `event_loop_time_ms` over the existing timer and microtask
queues. Timers are ordered by virtual due time and registration sequence;
microtasks drain after each task; intervals use a 1ms virtual floor and bounded
steps. The legacy pumps and rAF/idle remain unchanged and are not run by the
facade in this phase.

Verified on real V8 at commit `b211481` (feature commit `0bc75a2`): Linux
`40820152813`, Windows `40820163797`, each wheel lane `1495 passed, 2 skipped`.
The first attempt (`0bc75a2`) failed three stale pump non-goal guards, refreshed
in `b211481`. The full suite collects 1497 items (1476 previous + 21 tests). See
`docs/m11_29_report.md`.

### 19. M11-30 integrated animation frames and idle callbacks into the facade

Decided/verified `2026-10-29`.

M11-30 extends the M11-29 facade to drive `requestAnimationFrame` at fixed 16ms
virtual frame boundaries and `requestIdleCallback` one round at a time when no
timer/frame is due. Priority is due timer → due frame → idle; every task is
followed by a microtask checkpoint. `tick()` runs one current-time turn;
`advance()` and `run_until_idle()` cover all four queues with bounded steps.
The legacy one-queue pumps are unchanged and do not advance the facade clock.

The first verification attempt (`32f9289`) hung on every lane: the clock jump in
`advance()` / `run_until_idle()` used the timer id returned by
`next_timer_due()` as a due timestamp, so a future timer whose id was not
greater than the current clock spun the loop without counting a step.
`7dde955` looks up `due_ms` instead.

Verified on real V8 at commit `7dde955` (feature commit `32f9289`): Linux
`40826630371`, Windows `40826634489`, each wheel lane `1509 passed, 2 skipped`.
The full suite collects 1511 items (1497 previous + 14 tests). See
`docs/m11_30_report.md`.

### 20. M11-31/M11-32 added a virtual performance clock and minimal form validation

Decided/verified `2026-10-29`.

M11-31 exposes `performance.now()` / `performance.timeOrigin` over the
M11-29/M11-30 facade clock and passes the current virtual timestamp to
`requestAnimationFrame` callbacks. M11-32 adds a minimal constraint-validation
surface: `willValidate` / `validity` / `validationMessage` / `checkValidity()` /
`reportValidity()` / `setCustomValidity()` on controls, form-level aggregation,
and target-only `invalid` events. Supported constraints are `required`,
`minlength` / `maxlength`, email/URL `typeMismatch`, and custom errors; pattern,
min/max/step, radio-group semantics, and native UI remain deferred.

The first verification attempt (`faf5e28`) failed one new validation test
because the test helper omitted the `r` id; `a88b69d` fixed the test.

Verified on real V8 at commit `a88b69d` (feature commit `faf5e28`): Linux
`40831677507`, Windows `40831682182`, each wheel lane `1540 passed, 2 skipped`.
The full suite collects 1542 items (1511 previous + 31 tests). See
`docs/m11_31_32_report.md`.

### 21. M11-33 added OS-backed Crypto random APIs

Decided/verified `2026-10-29`.

M11-33 adds a read-only `crypto` global with `getRandomValues()` and
`randomUUID()`. `getRandomValues` accepts all integer TypedArrays, fills the
view's byte range, returns the same view, enforces the 65536-byte quota with a
`RangeError` (no `DOMException` in this runtime), and rejects
non-integer/missing/detached inputs with `TypeError`. `randomUUID()` returns a
lower-case RFC 4122 v4 UUID. `watch_apis` records both calls.

Randomness is the runtime's **one deliberate non-deterministic surface**: the
platform CSPRNG (advapi32 `SystemFunction036` on Windows, `getrandom` with a
`/dev/urandom` fallback on Linux) and no seed/replay mode. `crypto.subtle`,
`CryptoKey`, hash/AES/RSA/ECDH/HMAC/KDF/digest algorithms, deterministic
seeding, and a Python Crypto API remain out of scope.

Verified on real V8 at commit `c9b2fb5`: Linux `40834145493`, Windows
`40834153439`, each wheel lane `1553 passed, 2 skipped`. The full suite collects
1555 items (1542 previous + 13 tests). See `docs/m11_33_report.md`.

### 22. M11-34 expanded the CSS selector engine

Decided/verified `2026-10-29`.

M11-34 replaces the single-token selector matcher with a small CSS Selectors
engine shared by `querySelector[All]`, `matches()`, and `closest()`. It supports
selector lists, compound selectors, type/universal selectors, all four
combinators, and attribute selectors (`[a]`, `=`, `~=`, `|=`, `^=`, `$=`, `*=`)
with quoted/unquoted values. Attribute names are case-insensitive and values
case-sensitive; element-scoped queries keep the subtree-includes-self semantics.
Malformed/unsupported selectors retain stable empty/null/false behavior.
Pseudo-classes/elements, escapes, namespaces, and `i`/`s` flags are deferred
(M11-35 was subsequently used for BOM metadata; pseudo-classes remain a later
selector slice).

The first verification attempt (`a8fe60d`) failed one refreshed
`closest('div.box')` expectation (the engine correctly returned the ancestor
`a`, not `c`); `49f8582` fixed the test.

Verified on real V8 at commit `49f8582` (feature commit `a8fe60d`): Linux
`40855935052`, Windows `40855940659`, each wheel lane `1565 passed, 2 skipped`.
The full suite collects 1567 items (1555 previous + 12 tests). See
`docs/m11_34_report.md`.

### 23. M11-35 completed deterministic BOM metadata

Decided/verified `2026-10-30`.

M11-35 adds the remaining deterministic window/screen/navigator metadata:
`window.name` (Page-persistent mutable string), `window.length`,
`screenLeft` / `screenTop`, `isSecureContext` (base-URL-derived),
`screen.availLeft` / `availTop` / `orientation` (derived from dimensions), and
`navigator.maxTouchPoints` / `pdfViewerEnabled` / `doNotTrack` / a read-only
`connection` object. The flat environment grows from 27 to 36 keys, with nested
`navigator` / `screen` forms and strict type validation. No navigation,
networking, rendering, dialogs, performance marks, structuredClone, or Python
BOM API is added.

Verified on real V8 at commit `aa23c57`: Linux `40990275470`, Windows
`40990279247`, each wheel lane `1599 passed, 2 skipped`. The full suite collects
1601 items (1567 previous + 12 new tests + 22 environment parametrizations). See
`docs/m11_35_report.md`.

### 24. M11-36..M11-40 completed the deterministic BOM stubs

Decided/verified `2026-10-30`.

The batch adds deterministic `alert` / `confirm` / `prompt` / `print` stubs, a
virtual `performance` mark/measure timeline with entry queries and clears,
bounded `structuredClone` (including cycles, boxed primitives, and shared
cloned view buffers), single-context `window.parent` / `top` / `frames` /
`opener` metadata, and Promise-based `scheduler.postTask` over the existing
timer queue. `navigator.userAgentData` is intentionally not implemented; a
caller that wants a Chromium identity supplies one through
`Page(environment=...)`. `parent` and `frames` are replaceable, `top` remains
unforgeable/read-only, and `opener` is writable, matching browser
browsing-context metadata without adding child contexts.

The first verification attempt (`84a8850`) exposed three test-level collisions
and one stale expectation: `let frames` and `var parent` collided with the newly
installed globals, and a `structuredClone` assertion had the wrong formatting.
`512117c` corrected the semantics, refreshed the affected historical tests, and
tightened structuredClone view identity/offset handling.

Verified on real V8 at commit `512117c`: Linux `40997424174`, Windows
`40997427191`, each wheel lane `1617 passed, 2 skipped`. The full suite collects
1619 items (1601 previous + 18 new tests). See
`docs/m11_36_40_report.md`.

### 25. M11-41..M11-45 completed deterministic BOM viewport/media/device metadata

Decided/verified `2026-10-30`.

The batch adds a static `window.visualViewport` and window flags
(`origin` / `crossOriginIsolated` / `closed` / `frameElement`), a bounded
`matchMedia()` evaluator with no dynamic events, deterministic Promise-based
`navigator.storage` (`estimate` / `persisted` / `persist`), a bounded
`navigator.permissions.query()` that reports `"prompt"` for known permission
names, and empty legacy `navigator.plugins` / `mimeTypes` plus
`javaEnabled() === false`. No layout, real storage, OS permissions, network, or
new Python/environment surface is added. `navigator.userAgentData` remains
deliberately deferred.

The first verification attempt (`f3cebcb`) failed one test assertion because a
JS `null` joined into a string as an empty field instead of `"null"`; `61abc3b`
fixed only the test. Verified on real V8 at commit `61abc3b`: Linux
`41000182750`, Windows `41000186396`, each wheel lane `1626 passed, 2 skipped`.
The full suite collects 1628 items (1619 previous + 9 new tests). See
`docs/m11_41_45_report.md`.

### 26. Host access trace first slice (steps 1-3)

Decided/verified `2026-10-30`, following `docs/host_access_tracing_plan.md`
without assigning a new milestone number.

The first slice adds a separate Page-level `start_access_trace` /
`stop_access_trace` / `read_access_trace` channel for native HostObject
`property_getter` / `property_setter` / `method_callback` entries. Events are
`phase: "enter"`, carry sequence/generation/stable native object ID/type/label/
member/operation/resource/source kind, use earliest-N capacity with explicit
drops, support object-type filters, and do not add a JS-visible API or change
the five existing watch channels. The native hook fires before the concrete host
implementation; read-only writes and method-reference reads are not recorded.

Step 2/3 entry points are `property_getter`, `property_setter`, and
`method_callback` only; `window` data properties, plain BOM objects, user
objects, method-reference reads, and missing-property probes remain explicitly
out of scope. Step 4 (missing-property probes) is the next design gate.

The first verification attempt (`edb3dd7`) failed one test that assumed an
object-toString conversion would throw; `44fc847` switched the fixture to a
deterministic non-element `appendChild` throw. The runtime path was unchanged.
Verified on real V8 at commit `44fc847`: Linux `41015201477`, Windows
`41015206089`, each wheel lane `1646 passed, 2 skipped`. The full suite collects
1648 items (1628 previous + 20 new tests). See `docs/host_access_trace.md`.

### 27. Host access trace missing-property probes (step 4)

Decided/verified `2026-10-30`.

HostObject templates now install a named getter with `kNonMasking` +
`kOnlyInterceptStrings`, plus a no-op named query handler. Missing string-key
reads produce a `get_probe` event with `resolution: "missing"` and return
`Intercepted::kNo`; normal undefined/prototype lookup and descriptors are
unchanged. A real own/prototype property guard (`HasRealNamedProperty` chain
walk) suppresses false probes for existing properties, including value-
`undefined` own properties and prototype properties. Proxy/host prototypes are
treated conservatively as present. Numeric indices, Symbols, non-HostObject
objects, `in`, delete, enumeration, and descriptors remain outside this slice.
`resolution` currently emits only `"missing"`; no present/unknown classification
is emitted.

The first probe attempt (`76baaa2`) exposed query-path and existing-property
false probes; `8995b89` added the no-op query handler and real-property guard.
Verified on real V8 at commit `8995b89`: Linux `41017981567`, Windows
`41017987566`, each wheel lane `1656 passed, 2 skipped`. The full suite collects
1658 items (1648 previous + 10 probe tests). See `docs/host_access_trace.md`.

### 28. Host access trace native BOM callbacks (step 5a)

Decided/verified `2026-10-30`.

The first step-5 group records independent native BOM callback calls without
changing plain-object descriptors, prototypes, function identity, or `this`:
`performance` methods, `crypto` methods, and Storage methods plus the Storage
`length` getter. `performance`/`crypto` use stable native identity tokens;
`localStorage` and `sessionStorage` use their distinct backing store pointers as
object IDs and both report `object_type: "storage"` / label `"storage"`. Property
reads on these plain objects (other than Storage `length`) remain the next
step-5 group; value/argument/return summaries remain step 6.

Verified on real V8 at commit `ac80ee8`: Linux `41019395760`, Windows
`41019399775`, each wheel lane `1660 passed, 2 skipped`. The full suite collects
1662 items (1658 previous + 4 BOM-call tests). See
`docs/host_access_trace.md`.

### 29. Host access trace intrinsic window metadata (step 5b)

Decided/verified `2026-10-30`.

Read-only window metadata is now exposed through native accessors that record
`get` events with `object_type: "window"` and label `"window"`:
`devicePixelRatio`, `innerWidth`, `innerHeight`, `outerWidth`, `outerHeight`,
`screenX`, `screenY`, `screenLeft`, `screenTop`, `length`, `isSecureContext`,
`origin`, `crossOriginIsolated`, `closed`, and `frameElement`. `window.name`
records `get`/`set` through its existing accessor. Values, read-only assignment
behavior, and strict-mode errors are unchanged. The data-to-accessor descriptor
change is intentional for these fields; `parent` / `top` / `frames` / `opener`
keep their prior descriptors and remain untraced in this group.

Verified on real V8 at commit `e19f54d`: Linux `41020686185`, Windows
`41020689881`, each wheel lane `1664 passed, 2 skipped`. The full suite collects
1666 items (1662 previous + 4 window tests). See
`docs/host_access_trace.md`.

### 30. Host access trace nested metadata (step 5c)

Decided/verified `2026-10-30`.

`navigator.connection` and `screen.orientation` are now nested HostObjects, so
their property reads, missing string-key probes, and backing object identity use
the normal access-trace channel. Each nested property read also records the
parent getter (e.g. `navigator.connection` before `connection.effectiveType`).
`performance.timeOrigin` is now a traced read-only accessor on the otherwise
plain performance object. Values and read-only behavior are unchanged.

The first attempt (`9567761`) had two test expectations that assumed one event
per nested access; `924effd` corrected them to include repeated parent getters
and the new timeOrigin event. The runtime behavior was intended.

Verified on real V8 at commit `924effd`: Linux `41022649736`, Windows
`41022653765`, each wheel lane `1667 passed, 2 skipped`. The full suite collects
1669 items (1666 previous + 3 nested tests). See
`docs/host_access_trace.md`.

### 31. Host access trace static visualViewport (step 5d)

Decided/verified `2026-10-30`.

`visualViewport` is now a `VisualViewportHost` HostObject instead of a plain JS
object, so metadata reads, writable `onresize`/`onscroll`, no-op event-target
method calls, and missing string-key probes enter the normal trace channel. The
global property stays read-only; width/height still come from the Page
environment and method results are unchanged.

The conversion intentionally changes non-value characteristics, now documented
and tested: the instance prototype is the host-object template prototype; no-op
methods are writable/configurable; the writable handler descriptors are
non-configurable; read-only metadata descriptors keep their data shape but
descriptor reads evaluate the native getter and therefore emit a `get` event.
The fixed bootstrap was adjusted to read `innerWidth`/`innerHeight` once for the
static media evaluator, keeping genuine `internal` source attribution.

The first CI attempts failed only on test expectations (descriptor getter
invocation, `Array.join` of undefined, host-object descriptors/prototype); the
final commit `c87ffbe` carries the verified tests and runtime behavior.

Verified on real V8 at commit `c87ffbe`: Linux `41025891916`, Windows
`41025896654`, each wheel lane `1671 passed, 2 skipped`. The full suite collects
1673 items (1669 previous + 4 visualViewport tests). See
`docs/host_access_trace.md`.

### 32. Host access trace navigator.storage manager (step 5e)

Decided/verified `2026-10-30`.

`navigator.storage` is now exposed by `NavigatorHost` as a cached plain object
whose `estimate` / `persisted` / `persist` methods are native callbacks. The
parent read records a navigator `get`; each method call records a
`storage_manager` `call` using a stable native token. This keeps the M11-43
plain-object shape: `Object.prototype`, cached identity, read-only method
descriptors, unchanged results, and unchanged rejected read-only writes. No
manager descriptor/prototype change is needed.

Manager property reads/probes, method-reference reads, and Promise/estimate
values remain untraced and are documented as such. This slice passed on its
first CI attempt.

Verified on real V8 at commit `f91665f`: Linux `41027870583`, Windows
`41027874811`, each wheel lane `1675 passed, 2 skipped`. The full suite collects
1677 items (1673 previous + 4 storage-manager tests). See
`docs/host_access_trace.md`.

### 33. Host access trace navigator.permissions (step 5f)

Decided/verified `2026-10-30`.

`navigator.permissions` is exposed by `NavigatorHost` as a cached plain object
whose `query()` method is a native callback. The parent read is traced, each
query call is traced, and returned PermissionStatus objects keep their M11-44
plain shape while exposing `name` / `state` through traced native accessors and
the no-op event-target methods through traced native callbacks. Status identity
is grouped by the fixed per-permission descriptor; different permission names
get different IDs and IDs reset with a new generation.

The exact rejection messages, synchronous descriptor-getter exception, writable
`onchange`, and fresh status object per query are preserved. `onchange`
reads/writes, status missing-property probes, and Promise values remain
untraced.

The first CI attempt failed only on a test expectation (`Array.join` renders
`null` as an empty field); the final commit `18e674e` corrects the test.

Verified on real V8 at commit `18e674e`: Linux `41031830520`, Windows
`41031835192`, each wheel lane `1680 passed, 2 skipped`. The full suite collects
1682 items (1677 previous + 5 permissions tests). See
`docs/host_access_trace.md`.

### 34. Host access trace matchMedia results (step 5g)

Decided/verified `2026-10-30`.

`matchMedia` remains a JS function (so its non-native `toString` is unchanged)
and keeps the bounded JS query evaluator. A temporary native factory is captured
by the bootstrap in its closure and deleted from the global immediately. Each
result is a fresh `MediaQueryListHost` wrapper over a Page-owned backing cached
by (media string, matches); repeated queries share the backing identity, and
different queries do not. `media`/`matches` reads, the five no-op listener
methods, and missing probes are traced. `onchange` stays a plain per-wrapper own
property and is untraced.

Documented tradeoffs: HostObject template prototype, writable/configurable no-op
methods, descriptor reads that evaluate the media/matches getters, UTF-16 query
storage for exact text, and one backing per unique query/matches until the next
`load()`.

Verified on real V8 at commit `7d35a30`: Linux `41032945394`, Windows
`41032950281`, each wheel lane `1683 passed, 2 skipped`. The full suite collects
1685 items (1682 previous + 3 matchMedia tests). See
`docs/host_access_trace.md`.

### 35. Host access trace legacy navigator metadata (step 5h)

Decided/verified `2026-10-30`.

`navigator.plugins` / `mimeTypes` are cached frozen empty arrays returned by
`NavigatorHost`, so parent reads record navigator `get` events while array
element reads stay untraced. `navigator.javaEnabled` is a cached native function
exposed as a read-only property: the property read records `get`, the call
records `call` with its own stable token and returns `false`. Array identity,
frozen state, read-only assignment behavior, and data descriptors are preserved;
the function is native now, so its `toString()` differs.

### 36. Host access trace window aliases (step 5i)

Decided/verified `2026-10-30`.

`window.parent` / `top` / `frames` / `opener` are traced native accessors backed
by per-generation PageState overrides. `parent`/`frames` default to window,
`top` is always window, and `opener` is null. Reads record `get`;
`parent`/`frames`/`opener` writes record `set` and store a replacement that resets
on `load()`; `top` stays read-only. The writable aliases keep their configurable
attributes so delete behavior and top-level `let` declarations are unchanged.
The first attempt (`ac4e1f5`) used non-configurable accessors and broke
`let frames`; `b936307` fixed the attributes.

Verified on real V8 at commit `b936307`: Linux `41035577072`, Windows
`41035582564`, each wheel lane `1690 passed, 2 skipped`. The full suite collects
1692 items (1685 previous + 3 legacy-navigator + 4 window-alias tests). This
completes all planned step-5 object groups; remaining plain-property/returned-
collection gaps are documented non-goals. See `docs/host_access_trace.md`.

### 37. macOS arm64 V8-linked release wheels

Decided/verified `2026-10-30`.

macOS release support mirrors Linux/Windows: `tools/build_v8_macos.sh` builds the
pinned V8 monolith (arm64 by default) and `release-macos.yml` caches it, builds
cp311–cp314 wheels on `macos-15` (Apple Silicon), installs and tests each wheel,
and publishes on tags. macOS uses the platform libc++ with the allocator shim
disabled (SDK visibility conflict), keeps the V8 sandbox off, and sets
`mac_deployment_target=11.0`. CMake links Foundation/CoreFoundation for the
static monolith. Intel/x64 and universal2 remain unbuilt.

The first build (`41040030305`) failed in `allocator_shim_apple.cc`; disabling
`use_allocator_shim` / `use_partition_alloc_as_malloc` fixed it. Verified in run
`41043433081`: wheels
`iv8-0.0.1-cp3xx-cp3xx-macosx_11_0_arm64.whl`, V8 `15.0.245.19`, each lane
`1690 passed, 2 skipped` (full suite 1692).

### 38. Host access trace value/argument/return summaries (step 6a)

Decided/verified `2026-11-02`.

The generic HostObject get/set/call path now attaches completion metadata to the
existing enter event: `outcome` (`returned`/`threw`), `value_summary` for get/set,
`argument_count` plus up to eight `argument_summaries` for calls, and
`return_summary` for returned calls. Completion is keyed by `seq`, so nested
accesses during the implementation cannot steal it. Summaries inspect primitive
types only and never run user `toString`/`valueOf` or property Gets; strings are
UTF-8, capped at 64 display bytes with the original length, and skip conversion
above 4096 bytes. Event counts and `phase: "enter"` are unchanged.

The slice is intentionally partial for step 6: native-callback summaries,
method-reference reads, `in`/delete/enumeration/descriptors, Reflect target
identity, exception messages, stacks, and timing remain pending.

Verified on real V8 at commit `4d0800b`: Linux `41383785169`, Windows
`41383788221`, and macOS arm64 `41384345701`, each wheel lane `1696 passed,
2 skipped`. The full suite collects 1698 items (1692 previous + 6 value-summary
tests). See `docs/host_access_trace.md`.

### 39. Host access trace method-reference reads (step 6b)

Decided/verified `2026-11-02`.

HostObject method properties are now function-valued accessors. A read records
`get_method`; the function is created lazily and cached in a V8 private slot on
the wrapper, preserving identity, writability/configurability/enumerability, and
override/delete behavior. A normal `receiver.method(...)` read is folded into one
`call` when it is the last trace event; if another access intervenes, the
`get_method` remains and a separate call is recorded. Method assignment records
`set`, and non-function overrides read as ordinary properties rather than
`get_method`.

The folding rule is intentionally conservative and documented: descriptor reads
instantiate the accessor and may produce `get_method`; detached references are
not calls; no user `toString`/`valueOf` is executed. Coverage operations now
include `get_method`.

Verified on real V8 at commit `c13bdf5`: Linux `41395700932`, Windows
`41395704544`, and macOS arm64 `41396277098`, each wheel lane `1699 passed,
2 skipped`. The full suite collects 1701 items (1698 previous + 3
method-reference tests). See
`docs/host_access_trace.md`.

### 40. Host access trace delete/enumeration/define operations (step 6c)

Decided/verified `2026-11-02`.

HostObject named-property handlers now keep the interceptor active for existing
string keys (removed `kNonMasking`, kept `kOnlyInterceptStrings`) and record
three request events: `delete`, `own_keys` (empty member), and
`define_property`. Delete and define events are written before V8 applies the
operation, so a failed deletion still leaves evidence of the request. Every
callback returns `Intercepted::kNo` or an empty extra-key array, so lookup,
deletion results, enumeration order, descriptors, and definition behavior are
unchanged.

The named descriptor callback was implemented first (`d314256`) but removed
before verification. CI showed V8 invoking it for internal property bookkeeping
beyond explicit queries — for example, adding the per-wrapper matchMedia
`onchange` through native `Set` — which polluted ordinary traces with
indistinguishable `get_own_property_descriptor` events. Descriptor queries and
`in`/`hasOwnProperty` remain deferred; the latter has no reliable non-invasive
record point in the no-op query callback. A descriptor read may still evaluate a
native getter and emit `get`/`get_method`, but no descriptor operation event.

The operations currently carry only common fields, not completion summaries.
Coverage operations grow from five to eight entries.

Verified on real V8 against the tree of commit `96c7c00` (the release runs used
the identical tree `2addf62`, cleanly re-committed as `96c7c00`): Linux
`41399273630`, Windows `41399284773`, and macOS arm64 `41399294680`, each wheel
lane `1704 passed, 2 skipped`. The full suite collects 1706 items (1701 previous
+ 5 operation tests). See `docs/host_access_trace.md`.

### 41. Host access trace query wrappers, target metadata, native summaries, exception metadata (step 6d–6h)

Decided/verified `2026-11-02`.

The remaining step-6 surface is covered without changing the raw named
interceptor behavior:

- **Explicit query APIs use JS wrappers.** When tracing starts, the runtime
  wraps `Object.prototype.hasOwnProperty`, `Object.hasOwn`, `Reflect.has`,
  `Object.getOwnPropertyDescriptor`, and `Reflect.getOwnPropertyDescriptor`.
  They record `has` / `get_own_property_descriptor` only for HostObject targets,
  preserve the original receiver/arguments/results/throws, and are reinstalled
  after `load()`. A cached pre-trace reference, the `in` operator, and
  non-HostObject targets are documented blind spots. The named descriptor
  callback remains uninstalled because V8 invokes it for internal property
  bookkeeping (the lesson from step 6c).
- **Reflect watch hits gain target metadata.** `Reflect.get` / `has` / `ownKeys`
  hits carry `target_type` / `target_label`; unknown targets are marked
  explicitly. This is metadata only and does not merge the independent channels.
- **Native summaries share one implementation.** Primitive/type-only
  value/argument/return summaries now cover traced native BOM callbacks and
  getters as well as the generic HostObject path; no user `toString`/`valueOf`
  or property get runs.
- **Exception metadata is synchronous and safe.** A temporary stack `TryCatch`
  is installed only for retained events. On a throw, V8 message/stack metadata
  fills `exception_name`, `exception_message`, `exception_location`, and
  `exception_stack`, then the original exception is rethrown. User-defined
  `stack` properties are never read. Asynchronous exception metadata, general
  call-site locations, and timing remain out of scope.
- **Verification.** First full batch `8f8dc23` failed one query test because the
  `Reflect.getOwnPropertyDescriptor` wrapper lacked its completion scope. The
  fixed tree `bd148c2` (cleanly re-committed from the release-tested `72c00ed`)
  passed Linux `41406392044`, Windows `41406401506`, and macOS arm64
  `41406410844`, each reporting `1714 passed, 2 skipped` (1716 items).

See `docs/host_access_trace.md`.

### 42. Host access trace usage report/workflow (step 7)

Decided/verified `2026-11-02`.

Step 7 is implemented entirely in the Python facade: no new native event type,
JS-visible global, or top-level export. `Page.access_trace_report(clear=False,
progress=None)` builds an aggregated view from `read_access_trace`:

- Access groups are keyed by object type/label/object ID/member/operation and
  retain first/last `seq`, count, first resource/source, optional resolution,
  and outcome counts. Missing-property candidates are grouped separately.
- `trace` and `coverage` preserve capacity/filter/generation/coverage
  boundaries. Structured warnings report capacity overflow, active object-type
  filters, a stopped/never-started trace, and an empty snapshot.
- The default is non-destructive (`clear=False`); `clear=True` snapshots then
  clears the raw log. `progress` is a caller-supplied dict copied verbatim for
  event-loop budget/completion context, not interpreted by the runtime.
- Raw events remain the source of truth and are available through
  `read_access_trace`; the report is a dynamic-run view, not a static
  dependency list.

The boundary/report shape and recommended workflow are frozen in
`docs/host_access_trace_workflow.md`. Tests:
`test/test_access_trace_report.py` (6 items). The first attempt (`3fcc156`)
failed one stopped-report warning expectation because capacity warnings persist
with retained events; `c678ede` (identical tree to the tested `62af2e6`) corrected it. The full
suite then collected 1722 items; Linux `41426804187` and Windows `41426817304`
each reported `1720 passed, 2 skipped`. A macOS arm64 fallback release build
(`41466841016`, macos-14, cached V8 monolith, `macosx_11_0_arm64` wheels) also
reported `1720 passed, 2 skipped`; the official macos-15 runner run was
cancelled while queued and produced no test failure.

The next work item became `M11-46` on the object-oriented common-API track
(entry 43); the selector follow-up remains unassigned.

### 43. Document.cookie — first Document slice of the common-API track

Decided/verified `2026-11-02`.

The project direction changed from filling isolated BOM/DOM gaps to completing
commonly used browser objects one at a time. `Document` is the first object, and
`M11-46` is its first slice: `document.cookie`.

- **Numbering.** `M11-46` had been an unassigned placeholder ("the selector
  follow-up or another gap item"). It is now assigned to this slice. Selector
  pseudo-classes were never numbered and remain a deferred, unassigned
  follow-up. This avoids renumbering and records the choice explicitly.
- **Storage.** The jar is owned by `PageState`, not `DocumentHost`, so entries
  survive `load()` generations and are isolated per `Page`. It is never persisted
  or shared across processes.
- **Determinism.** There is no wall clock. `max-age <= 0` deletes; `expires` is
  parsed as an HTTP date and deletes only when at or before the Unix epoch.
  Positive/later expiries never fire during a Page's lifetime. This keeps the
  default environment deterministic.
- **Parsing.** Only the first `name=value` pair is processed; ASCII OWS is
  trimmed; names update in place and new names append; malformed inputs are
  ignored. Attributes are case-insensitive and `path` / `domain` / `secure` /
  `SameSite` are accepted but ignored. Non-string assignments use ordinary
  `ToString` coercion, and conversion exceptions propagate.
- **Descriptor.** The property uses the standard writable HostObject native data
  property path. `Object.getOwnPropertyDescriptor` materializes a data descriptor
  (`value`, `writable: true`, `enumerable: true`, `configurable: false`) and
  evaluates the getter; this matches other writable HostObject properties.
- **Trace.** Reads/writes use the generic getter/setter path, so the access
  trace records `document` / `cookie` / `get|set` with ordinary completion
  metadata. No new trace event type or Python/JS API was added.

The first verification attempt (`f92887c`) failed only one new descriptor test
that assumed `get`/`set` accessors; `18f1f4b` corrected the test to the
framework's descriptor shape without runtime changes. The full suite collects
1727 items. Linux `41479330002`, Windows `41479338268`, and macOS arm64 fallback
`41482460847` each reported `1725 passed, 2 skipped` on tree `18f1f4b`; the five
new tests ran in every lane. See `docs/m11_46_document_cookie.md` and
`docs/m11_46_report.md`.

### 44. Document identity — title and URL/view aliases

Decided/verified `2026-11-02`.

The second Document slice of the common-API track adds the remaining commonly
used identity members without changing architecture:

- **Writable title.** `document.title` uses the ordinary writable HostObject
  path. Assignment coerces with `ToString` (conversion errors propagate
  unchanged), updates the document string, and reflects the value into the
  first parsed `<title>` element's aggregate `textContent`. Element children
  are detached like `textContent = ...`; a missing `<title>` is never created.
  A new `Page.load()` rebuilds the title from the new HTML.
- **URL aliases.** `document.documentURI` and `baseURI` return the current
  generation base URL. The runtime has no `<base href>` resolution, so both
  equal `document.URL`.
- **Single-context view/location.** `document.defaultView` is the context
  global (identical to `window` / `globalThis`). `document.location` returns
  the same `LocationHost` wrapper installed as the global `location`; it is
  read-only on the Document and adds no navigation.
- **Descriptors and trace.** The four aliases use `ReadOnly | DontDelete`
  (strict writes throw `TypeError`); `title` is a writable native data property
  whose descriptor materializes the value. All five members use the generic
  HostObject path and appear in the access trace as `document` / member /
  `get`, with `title` writes recorded as `set` plus completion metadata.
- **Non-goals.** `lastModified`, `<base href>`, title-element creation, entity
  decoding, `document.location` navigation, and multi-window/null `defaultView`
  behavior.

The full suite collects 1733 items. Linux `41483937440`, Windows `41483943983`,
and macOS arm64 fallback `41485210986` each reported `1731 passed, 2 skipped` on
tree `cc1c47d`; the six new tests ran in every lane and all lanes passed on the
first attempt. See `docs/m11_47_document_identity.md` and
`docs/m11_47_report.md`.

### 45. Text-node architecture — M11-48 node foundation

Decided/verified `2026-11-03`.

The user approved replacing the element-only DOM boundary with a browser-style
node model before continuing the common-API track. This supersedes the M2-7
stored `textContent` aggregate and the M11-5 "characterData is inert" decision.

- **Node model.** `DomNode` gains a `NodeKind` (Element 1 / Text 3 / Comment 8 /
  DocumentFragment 11) and character `data`. The parser emits Text nodes for
  all character runs (including whitespace and top-level text) and Comment
  nodes; adjacent text merges. `script`/`style` are raw text and
  `title`/`textarea` are RCDATA. Entity decoding and full HTML5 parsing remain
  out of scope.
- **Live text.** `textContent` is computed from Text descendants in tree order
  (comments excluded) and assignment replaces children with zero or one Text
  node. The stored aggregate and source ranges are removed.
- **Hosts and wrappers.** `NodeHost` is the shared base; `ElementHost` is
  refit, and `CharacterDataHost` (Text/Comment) plus `DocumentFragmentHost` are
  added. The host cache/wrapper path dispatches by node kind; DOM argument
  helpers accept any node. Text/Comment expose nodeValue/data/length and raw
  navigation but not EventTarget or tree-editing methods. Fragment insertion
  moves children and empties the fragment.
- **Navigation/selectors.** `childNodes` includes all kinds; `children`,
  element child/sibling variants, document collections, and selector results
  stay element-only. `+`/`~` skip Text/Comment siblings.
- **Observer.** `characterData`/`characterDataOldValue` are active for
  Text/Comment targets and subtree/document observation; childList arrays wrap
  nodes by kind.
- **Trace.** New object types `text`, `comment`, `document_fragment` are valid
  filters and coverage entries.
- **Deviations.** Document is not a Node (`document.childNodes` absent);
  Text/Comment/Fragment event methods and CharacterData helpers are deferred;
  fragment mutation-record ordering is the documented runtime contract.
- **Title/textarea.** `document.title` uses a real title Text child and keeps
  the M11-47 no-title-element extension; textarea seeds and option text/value/
  label fallbacks use live text.

The full suite collects 1746 items. Linux `41562778133`, Windows `41562781320`,
and macOS arm64 fallback `41563750355` each reported `1744 passed, 2 skipped` on
tree `3f4940f`; the 13 new tests ran in every lane. The first attempt failed
only two new-test expectations (absent `document.contains`, int/str comparison)
and was corrected without runtime changes. See
`docs/m11_48_node_foundation.md` and `docs/m11_48_report.md`.

The next planned slice is M11-49: HTML string APIs (`innerHTML` / `outerHTML` /
`insertAdjacentHTML`) and variadic string tree methods, enabled by this
foundation.

### 46. HTML string APIs and variadic tree methods — M11-49

Decided/verified `2026-11-03`.

The common-API track added the HTML-string and variadic DOM manipulation
surface on top of the M11-48 node foundation.

- **innerHTML/outerHTML.** Writable Element properties. Fragment insertion uses
  the existing parser with scripts kept inert and parsed controls initialized
  (values, select normalization, reset baselines). outerHTML on a parentless
  element is a no-op. No document-level innerHTML/outerHTML or `<template>`
  content model.
- **Serialization.** Deterministic: lowercase tags, id/class first, remaining
  attributes ASCII-sorted, double-quoted escaped values, void elements without
  end tags, comments as `<!--data-->`, script/style text raw, other text escaped.
- **Entities.** Bounded decoding (`amp`, `lt`, `gt`, `quot`, `apos`, `nbsp`,
  decimal/hex numeric) in normal text, RCDATA, and attributes; unknown names
  stay literal and invalid numeric references become U+FFFD. The full HTML
  named-entity table and full HTML5 parsing remain out of scope.
- **Adjacent APIs.** `insertAdjacentHTML`/`Element`/`Text` with four positions;
  invalid position → SyntaxError; missing required parent → TypeError;
  `insertAdjacentElement` accepts Element only.
- **Variadic methods.** `append`/`prepend`/`replaceChildren` on Element and
  DocumentFragment; `before`/`after`/`replaceWith` on Element/Text/Comment.
  Node arguments preserve identity; other values are stringified to Text nodes;
  fragment arguments move their children. Adjacent runtime Text nodes are not
  auto-merged (documented deviation).
- **Mutation records.** Replace-all operations queue one childList record with
  removed+added; append/prepend/before/after queue one addition record;
  replaceWith/outerHTML queue removal + addition.

The full suite collects 1758 items. Linux `41577570846`, Windows `41577574466`,
and macOS arm64 fallback `41578427318` each reported `1756 passed, 2 skipped` on
tree `52bafab`; the 12 new tests ran in every lane. The first attempt
(`e9af2c6`) failed 7 new tests because innerHTML/outerHTML were missing from the
ElementHost setter's early name guard; `8739b1a` fixed the routing. `52bafab`
corrected two test expectations (innerHTML is children-only; Array.join renders
null as empty). Historical tests passed from the first run aside from the
intentional guard updates. See `docs/m11_49_html_strings.md` and
`docs/m11_49_report.md`.

At the user's direction the next slice became M11-50 Window completion (see
§A); `document.write`/`writeln`/`open`/`close` plus `importNode`/`adoptNode`
were deferred behind the Window-first slices that followed (M11-51/M11-52),
then the remaining headless-browser gaps. DOM prototype chains are deferred to
a later stage.

### 47. Incremental Page refactoring with a real-V8 PR check

Approved/implemented locally `2026-11-03`; real-V8 release-verified `2026-11-04`.

Keep the public Page API and browser-compatibility boundaries unchanged. Start
by extracting the V8-independent selector parser into its own translation unit;
leave DOM matching and V8/host-object lifetime ownership in place. This avoids a
large rewrite or introducing abstractions for unapproved features.

Add a Linux x64 / Python 3.13 V8-linked push/PR workflow using the existing
manylinux build helper, pinned image, and monolith cache. Require explicit V8
linking, fail on missing interpreters/wheels, and test outside the checkout.
Full release interpreter/platform coverage remains unchanged. Configuring this
check as merge-required is a separate GitHub setting. The merge policy uses
the GitHub Actions app's `Linux x64 / Python 3.13 / V8` check with up-to-date
branches and administrator enforcement.

20,119 parser comparisons were identical under UBSan; the newly built V8-free
wheel passed `225 passed, 1564 skipped` (focused: `4 passed, 25 skipped`). These
local results are distinct from runtime verification. Source `917cbfb` is now
verified by Linux `41759793220`, Windows `41759812090`, and macOS arm64
`41760140836`; all Python 3.11–3.14 lanes reported `1787 passed, 2 skipped`.
The macOS runner was macos-15 with a pinned source checkout and the release
branch cache; the temporary workflow configuration was restored. See
`docs/page_refactor.md` for source trees, artifacts, and evidence. M11-53 remains
the next Window feature milestone.

### 48. Second Page extraction — deterministic Cookie jar

Approved, implemented, and real-V8 release-verified `2026-11-04`.

Extract Cookie parsing, fixed-epoch expiry, serialization, and ordered storage
into a V8-independent `CookieJar` owned by value at the existing PageState member
location. Keep DocumentHost conversion/tracing and Page-owned lifetime intact.
Preserve the M11-46 contract, including permissive parsing and ignored origin/
path/security attributes; add no future Cookie features. Extend regression
coverage and use differential native validation plus all three real-V8 release
lanes. The original/extracted jars matched after all 30,033 writes under UBSan.
Source `347dfbf` passed Linux `41764895229`, Windows `41764904132`, and macOS
arm64 `41764990337`, Python 3.11–3.14 each `1793 passed, 2 skipped`; macOS
focused Cookie tests each `11 passed`. V8 CI `41764857600` passed. The temporary
macOS driver pinned the tested source and was restored afterward. See
`docs/page_cookie_refactor.md` for trees, artifacts, and verification evidence.
M11-53 stays the next feature slice.

### 49. Third Page extraction — shared minimal URL parser/resolver

Approved, implemented, and real-V8 release-verified `2026-11-04`.

Extract `UrlParts`, decomposition, and relative-reference resolution into a
string-only native module. Preserve M2-3/M8-2 bounded semantics and leave JS
coercion, URLSearchParams snapshots, secure-context policy, and all resource
ownership in the host layer. No WHATWG normalization upgrade or new browser
API. Verify original/extracted behavior differentially and run focused URL/
consumer tests plus the three real-V8 release matrices. Source `2e30d48`
passed Linux `41783823684`, Windows `41783830832`, and macOS arm64
`41783905526`, Python 3.11–3.14 each `1799 passed, 2 skipped`; macOS focused
runs each `76 passed`. V8 CI `41783767829` passed, as did 15,224 native
differential cases under UBSan. The pinned macOS driver was restored afterward.
See `docs/page_url_refactor.md` for trees and artifacts. M11-53 remains next.

### 50. Fourth Page extraction — query byte codec and pair serialization

Approved, implemented, and real-V8 release-verified `2026-11-04`.

Extract only byte-level form-URL encoding/decoding and ordered query pair
parsing/serialization. Leave the canonical V8 private-slot string, JS coercion,
mutation callbacks, validation, and URL snapshot behavior in the host layer.
Keep malformed escapes literal and preserve explicit ASCII encoding, duplicate
order, and empty keys/values. No new ownership or API surface. Use all-byte
native differential checks, focused query/URL tests, and the three real-V8
release matrices. Source `f017a01` passed Linux `41791203775`, Windows
`41791210361`, and macOS arm64 `41791328195`, Python 3.11–3.14 each
`1806 passed, 2 skipped`; focused macOS runs each `54 passed`. V8 CI
`41791168585` passed, as did 20,271 native all-byte comparisons under UBSan.
The pinned temporary macOS driver was restored afterward. See
`docs/page_query_refactor.md` for trees/artifacts; M11-53 stays next.

### 51. Fifth Page extraction — Base64 byte codec

Approved, implemented, and real-V8 release-verified `2026-11-04`.

Extract the existing standard encoder and forgiving decoder as byte-only native
functions. Keep JS coercion, Latin-1 checks, exception mapping, and V8 binary
strings in the host layer. Preserve padding rules, the six ignored whitespace
bytes, discarded bits, and native append/partial-output semantics; add no
Base64url/streaming/UTF-8 feature. Use old/new differential checks plus a standard
encoding reference, focused Base64/M8 tests, and all three release matrices.
Source `10151d4` passed Linux `41797209223`, Windows `41797219218`, and macOS
arm64 `41797389405`, Python 3.11–3.14 each `1816 passed, 2 skipped`; focused
macOS runs each `32 passed`. V8 CI `41797126420` passed, as did 14,955 native
differential cases under UBSan and the reference encoding check. The pinned
temporary macOS workflow was restored. See `docs/page_base64_refactor.md` for
trees/artifacts; M11-53 remains next.

### 52. Sixth Page extraction — bounded HTML entity codec and escaping

Approved, implemented, and real-V8 release-verified `2026-11-04`.

Extract string-only decoding and text/attribute escapers, retaining private
UTF-8 scalar emission and the bounded named lookup in that module. Preserve
all numeric/literal/lookahead/append semantics; leave DOM ownership, tokenizer,
raw-text/RCDATA classification, traversal, and mutation records in Page. No
HTML5 normalization or entity-table expansion. Use native differential and
focused HTML/consumer checks plus all release lanes. See
`docs/page_html_entities_refactor.md`. Source `85b2d20` passed Linux
`41828654174`, Windows `41828670556`, and macOS arm64 `41828851448`, Python
3.11–3.14 each `1822 passed, 2 skipped`; focused macOS runs each `63 passed`.
V8 CI `41828571144` and 20,070 native differential cases under UBSan passed.
The pinned temporary macOS workflow was restored. M11-53 stays next.

### 53. Readable access-trace presentation

Approved by the user's log-readability request, implemented, and real-V8
release-verified `2026-11-04`.

Extend only the Python monitoring facade with a keyword-only `format` on
`read_access_trace`: `raw` (the existing default dict) or `text` (concise lines).
Keep native capture, summaries, coverage, read/clear behavior, and aggregation
unchanged. Display empty strings explicitly, quote control characters, mark
truncation/type-only/missing data, and retain visible capacity warnings. Format
captured metadata without getters/eval or a callback bridge. Invalid format
arguments must fail before a destructive native read. Contract and test/release
evidence: `docs/access_trace_text.md`. Source `1599fd5` passed Linux
`41848358166`, Windows `41848373389`, and macOS arm64 fallback `41850244647`,
Python 3.11–3.14 each `1878 passed, 2 skipped`; focused macOS checks each
`79 passed`. V8 CI `41848183724` passed. The macos-15 attempt was cancelled
while queued; macos-14 used the same pinned source/cache and the temporary
configuration was restored. M11-53 remains the next browser feature.

### 54. Browser semantic repairs from offline Chrome comparison (`2026-11-05`)

The user approved fixing the reported DOM/BOM differences and closely related
behaviors. Implement shared node identity, reflected properties, bounded URL
reflection, live query collections, prototype accessors and receiver checks,
document tree edits, document.all, and bounded capability behavior. Observe
navigation intents without HTTP or reload. Async callback diagnostics are opt-in.
Verified `2026-11-06` on source `15edd82` (tree `905d1f671bc31fd25b2aee78c13258a6318ec36a`):
Linux `42064333308`, Windows `42064342679`, macOS arm64 `42064322136`, Python
3.11–3.14 each `1931 passed, 2 skipped`; focused macOS tests each `53 passed`.
V8 CI `42064100130` and the independent 27/27 report probe passed. The original
macOS workflow was restored. Contract and artifacts: `docs/browser_compatibility_repair.md`.
This explicitly supersedes the relevant historical snapshot/own-data-property
contracts, without expanding the M1 JSContext or enabling networking.

### 55. Web IDL object semantics and explicit offline capability failures

Approved on `2026-11-07` after the user's environment semantics checklist.
Implement ENV-01 through ENV-06 in the order of method binding, interface
inheritance and descriptors/enumeration. A context-private registry owns native
constructors and shared prototypes. Defining-interface brands survive prototype
mutation and functions dispatch on the actual receiver. Document owns a root Node
and its canonical wrapper. Standalone objects share the generation's lifetime.

The user selected object models and explicit failure behavior for execution
capabilities. Fetch rejects its Promise and XHR/Worker construction throws
`NotSupportedError`. Open returns null. Cross-document moves fail before
mutation while automatic adoption stays with the later import/adopt work.
Source `f42acae` was release-verified on all three platforms, Python 3.11–3.14,
each `2050 passed, 2 skipped`. The installed cp311 wheel matched all 75 original
capture probes. The contract and source/run/artifact evidence are
`docs/webidl_environment_semantics.md` and `docs/webidl_environment_report.md`.

### 56. Withdraw default open exposure after the NMPA regression

On `2026-11-07` the user reported NMPA returning 400 after the Web IDL repair.
Matched-input old/new/delete-open/restore-open controls isolated the new open
exposure. The pre-lifecycle Cookie was accepted and the overwritten post-lifecycle
Cookie was rejected. The default stub is withdrawn while keeping the other
object-model corrections. The Chrome open comparison becomes one declared
profile gap. The candidate restored NMPA document/data acceptance and Customs
controlled acceptance. The rejected recomputation's internal field remains open.
Source f882344 passed all release matrices with `2050 passed, 2 skipped,
1 xfailed` per lane. NMPA installed-wheel acceptance passed. The Customs caller's separate
second-hop Referer omission was isolated and corrected outside this repository.
Its original entry then passed three independent runs and a fourth content
check. The deeper rejected-recomputation field remains open. Evidence is in
`docs/native_binding_regression.md`.

### 57. Match Web API bindings to the reference browser

Decided and clarified `2026-11-07` at the user's request after the Customs
attribution controls.

Browser consistency determines API presence, implementation kind, shape and
behavior. Each approved API slice provides native bindings for methods exposed
natively by the reference browser. Capture per-API expectations for names,
arities, native source, constructability, own `prototype`, inheritance,
descriptors, receivers, identity, results and exceptions. Select factories and
constructor behavior to match that reference, including supported constructors.
Record missing APIs and profile differences in the runtime surface and task queue.

The combination **anonymous native + constructable + own `prototype`** reproduced
Customs HTTP 400 for the affected methods. Correcting only naming/native source
or only constructability on old source `15edd82` each produced 200 in all three
same-input comparisons. Reintroducing the combination on `f882344` produced 400
in all three comparisons. Each API's required shape comes from its browser
reference. The exact individual API and encoded Cookie field remain unresolved.

Record this requirement in `AGENTS.md` and `CLAUDE.md`, and extend the existing
offline browser comparisons for each new or changed native binding. Detailed
controls and the independent open/Referer timeline are in
`docs/native_binding_regression.md` under "Native method binding attribution".

### 58. Prepare the Page runtime source split and enforce move auditing

Confirmed `2026-11-08`, stage 0 validated `2026-11-14`. The source split uses
`iv8::browser`, shared inline trace tokens with cross-TU identity checks, private
common helpers and optional precompiled headers. Pure moves require zero gated
definition differences. Required V8 CI runs the 56 audit and regression cases.
Each PR requires local full real-V8 tests and the protected Linux/Python 3.13 V8
check. Each stage ends with the three-platform Python 3.11–3.14 release matrix.

Stage 0 source `973ac99` passed Linux and Windows release CI and the equivalent
local macOS arm64 release matrix, each lane `2090 passed, 2 skipped, 1 xfailed`.
Hosted macOS jobs exhausted runner capacity. The local fallback used four clean
wheel installations on macOS 26.5 and recorded source trees, Python versions and
wheel digests. The temporary macOS helper workflow was restored with a SHA guard.
`docs/page_state_split.md` records the verification routes and artifact evidence.
Stage 1.1 extracted crypto, Base64 globals and UTF-8 encoding callbacks.

### 59. Extract leaf callbacks with shared internal dependencies

Implemented `2026-11-14` in stage 1.1 on source `a3dcb20`. Crypto/RNG, Base64
globals and encoding callbacks live in private `browser/web` modules. Shared
ASCII normalization and watch/access recording have their definitions in
`browser/internal`, so leaf modules use shared helpers through internal headers.
The Page installer keeps the original callback installation sequence.

The audit matched 431 definitions with zero differences. Eight affected function
reflection profiles and all 258 global keys matched the baseline. Local real-V8
and required Linux CI reported `2090 passed, 2 skipped, 1 xfailed`, with 56 audit
checks. Existing signed comparison and aggregate initializer warnings were
recorded for later cleanup. Full stage 1 verification is recorded in decision 60.

### 60. Complete the leaf-module stage before extracting DOM data

Confirmed and verified `2026-11-14`. The user requested one PR for the remaining
stage 1 slices and one for stage 2: syntax/audit/tests precede PR submission,
then V8-linked platform builds. Stop after stage 2 for user confirmation.

Stage 1 source `f5dbea5` preserves inline host class definitions, Page-owned
stores, shared event helpers, bootstrap sizes and single-owner constants while
moving them into private leaf modules. The audit reports 403 identical definitions
and zero differences, and 17 reflected object graphs match. All 12 hosted
Linux/Windows/macOS Python 3.11–3.14 lanes passed `2090 passed, 2 skipped,
1 xfailed`; artifacts and restoration evidence are in `docs/page_state_split.md`.

### 61. Extract the DOM data layer without engine dependencies

Implemented and verified `2026-11-14`. Stage 2 groups all four
approved data-layer slices into one PR after stage 1 PR #17 merged as `747667b`.
Native definitions move unchanged into private `browser/dom` modules; shared
case conversion moves into V8-free `internal/text`. `NodeKind` is relocated
unchanged to a standalone header transitively included by `host_object.h`,
allowing the data layer to avoid V8 while retaining the existing type/API.
Page ownership and the runtime contracts are unchanged.

Seven translation units passed standalone strict compilation without PCH or
V8/Python headers. The move audit matched 317 definitions with zero differences;
20,000 old/new DOM cases matched under UBSan. Local full tests passed
`2090 passed, 2 skipped, 1 xfailed`, 56 audit checks passed, and 17 reflected
object graphs matched. Source `be5bdb4` passed all 12 hosted Linux/Windows/macOS
Python 3.11–3.14 release lanes with the same full-suite counts. Artifact IDs and
source/helper restoration records are in `docs/page_state_split.md`. Wait for
the user's confirmation before starting stage 3.

### 62. Split host objects with a member-aware move gate

Stage 3 authorized `2026-11-14`. Its seven slices proceed in dependency order,
with local syntax/full real-V8 tests before each PR, protected V8 CI before each
merge, and all release lanes before complete-stage acceptance. The leaf APIs,
installer order, ownership, bindings and native method shapes stay unchanged.

Steps 3.1–3.2 move whole event/node-host declarations into private headers. Step
3.3 separates 45 inline DocumentHost bodies. The explicit `--class-members
DocumentHost` audit gates its declaration contract/data and qualified method
implementations independently, preserving defaults, access, qualifiers and all
initializers. Unsupported member declarators fail closed; 27 added regressions
bring focused audit checks to 83. Generation-owned FileReader state stays in the
host layer; the later web module consumes it through DocumentHost. All seven slices are implemented; local tests
and 29 reflected object graphs match the verified stage 2 baseline. The complete
move audit matches 282 definitions with zero differences. Source `2f02535` passed
all 12 hosted Linux/Windows/macOS Python 3.11–3.14 release lanes, each
`2090 passed, 2 skipped, 1 xfailed`. The release receipt and artifact IDs
are in `docs/page_state_split.md`. Stage 4 remains outside this request.

### 63. Fix one Jetstar runtime factor at a time

Authorized `2026-11-14`. After version-separated evaluation, the user requested
per-repair Jetstar testing. An original-source replay and a separate diagnostic
copy prove that the first receiver is `window.history`, not a guessed parent.
JET-01 adds bounded native same-document History without changing the M1 kernel
or transport model. Each step records native/script hashes, first errors and
server verdict separately. Completing load or receiving 201 alone is not proof
of server success. The historical community runner cannot validate project Page.

History surface/behavior uses an isolated Chrome157 reference, while old
Chrome156 captures remain immutable. State serialization's Delegate has matching
no-RTTI/PCH-free compilation; Page-owned V8 handle teardown remains unchanged.
Local verification passes 30 focused / 2120 runtime / 83 audit tests (runtime:
2 skipped, 1 xfailed). Source `dd67e49` passed all 12 platform release lanes with
the same full-suite counts. A same-build deletion control restores the original
pushState failure, proving the first blocker. The unchanged
collector passes load and next reaches unsupported XHR, so no final server
root-cause or success claim is made. A subsequent, explicitly approved same-session
comparison runs the original collector into two HTTP201 POSTs after History, but
Cookie state stays -1. All two authorized POSTs are used; profile/adapter/upstream
conditions remain open and no additional factor is attributed. Stage 4 and larger
subsystems remain held.

## Pending Decisions

These require an explicit human or project-level choice before large work begins.

### A. Which concrete compatibility slice becomes the next numbered milestone?

Settled and implemented so far:

- `M11-1` — the **configurable host-environment baseline**
  (`Page(environment=...)` / `Page.get_default_environment()`, covering the `navigator`
  identity values, `screen`, and the `window` dimensions). See
  `docs/m11_1_host_environment.md`.
- `M11-2` — **`requestAnimationFrame` / `cancelAnimationFrame`** with the manual
  `Page.run_animation_frame()` pump. See `docs/m11_2_animation_frames.md`.
- `M11-3` — **`requestIdleCallback` / `cancelIdleCallback`** with the manual
  `Page.run_idle_callbacks()` pump. `options.timeout` is validated but deliberately
  not implemented. See `docs/m11_3_idle_callbacks.md`.
- `M11-4` — **`queueMicrotask(callback)`** on the existing manual `Page.run_jobs()`
  microtask pump. No new Python API and no fifth pump; a non-callable argument throws a
  JS `TypeError`; callbacks are FIFO and interleave with `Promise` reactions. Landed and
  verified on real V8 (Linux + Windows) on `2026-10-27`: Linux run `40471874328`,
  Windows run `40483069548`, commit `0305b49`, each `1213 passed, 2 skipped`. See
  `docs/m11_4_queue_microtask.md` and `docs/m11_4_report.md`.

- `M11-5` — **`MutationObserver`** — selected on `2026-10-28` from the ranked
  backlog (`docs/m11_compatibility_backlog.md`); boundary document
  `docs/m11_5_mutation_observer.md`. Landed and verified on real V8 (Linux +
  Windows) on `2026-10-28`: Linux run `40632597636`, Windows run `40632601387`,
  commit `4fa6469`, each `1265 passed, 2 skipped`. See `docs/m11_5_report.md`.
- `M11-6` — **Event subclass cluster** (`CustomEvent` / `MouseEvent` /
  `KeyboardEvent` / `FocusEvent`) — selected on `2026-10-28` from rank 2 of the
  backlog; boundary document `docs/m11_6_event_subclasses.md`. Verified in the
  five-slice batch: Linux run `40661574145`, Windows run `40661580891`, commit
  `35c85fe`, each `1352 passed, 2 skipped`. See `docs/m11_6_report.md`.
- `M11-7` — **Web Storage** (`localStorage` / `sessionStorage`, per-Page
  in-memory) — selected on `2026-10-28` from rank 3; boundary document
  `docs/m11_7_web_storage.md`. Verified in the same batch; see
  `docs/m11_7_report.md`.
- `M11-8` — **`Blob` / `File` / `FileReader`** — selected on `2026-10-28` from
  rank 4; boundary document `docs/m11_8_blob_file_reader.md`. Verified in the
  same batch; see `docs/m11_8_report.md`.
- `M11-9` — **Event cancellation** (`cancelable` / `defaultPrevented` /
  `preventDefault` / `stopImmediatePropagation`) — selected on `2026-10-28`
  from the gap inventory; boundary document
  `docs/m11_9_event_cancellation.md`. Verified in the same batch; see
  `docs/m11_9_report.md`.
- `M11-10` — **`classList` / `toggleAttribute`** — selected on `2026-10-28`
  from the gap inventory; boundary document `docs/m11_10_class_list.md`.
  Verified in the same batch; see `docs/m11_10_report.md`.
- `M11-11` — **Event capture phase + listener options** (`capture` / `once` /
  `passive`, `eventPhase`) — selected on `2026-10-28` from the gap inventory;
  boundary document `docs/m11_11_event_capture.md`. Verified on real V8
  (Linux + Windows) on `2026-10-28`: Linux run `40683001239`, Windows run
  `40683010032`, commit `a269aa9`, each `1370 passed, 2 skipped`. See
  `docs/m11_11_report.md`.

`M11-6` through `M11-10` were delivered as one five-slice batch on the
`m11-6-event-subclasses` branch, with one cold V8 build reused by the cached
verification run. `M11-11` followed with the master cache warmed first.

`M11-12` through `M11-17` are a six-slice DOM/web completeness batch selected
on `2026-10-28`: element attribute API, tree-edit conveniences,
`cloneNode`/equality, `URL.searchParams` snapshot, select extension, and nested
environment + `get_defaults()`. Boundary: `docs/m11_12_17_dom_web_batch.md`.
The batch is delivered and verified (Linux `40695004440`, Windows `40695029530`,
commit `8d606e9`, each wheel lane `1378 passed, 2 skipped`). After it lands, the
next slice (`M11-18`) should again be chosen from this backlog rather than
direction alone.

- `M11-18` — **Form-control attribute reflection** — selected on `2026-10-28`
  from the gap inventory (the ranked backlog's remaining entries need separate
  architecture decisions): input `type` / `disabled` / `readOnly` /
  `placeholder`, button `type` / `disabled`, `form.encoding`, and
  `option.label` / `index`. Boundary:
  `docs/m11_18_form_control_reflection.md`. Verified on real V8 (Linux
  `40698705892`, Windows `40698728631`, commit `08350ce`, each wheel lane
  `1386 passed, 2 skipped`); see `docs/m11_18_report.md`.

- `M11-19` through `M11-23` — **DOM/form completeness batch** — selected
  `2026-10-28` from the gap inventory: multi-token class queries and
  element-level `getElementsByClassName`, `document.getElementsByName`,
  extended form reflection, select `length` / `item` / `namedItem`, and
  deterministic document metadata. Boundary:
  `docs/m11_19_23_dom_form_batch.md`. Verified on real V8 (Linux
  `40704330688`, Windows `40704362549`, commit `999c851`, each wheel lane
  `1412 passed, 2 skipped`); see `docs/m11_19_23_report.md`.

- `M11-24` through `M11-28` — **host environment / console batch** — selected
  `2026-10-28`: navigator metadata/identity, screen depth, outer window
  geometry, and console method extensions. Boundary:
  `docs/m11_24_28_host_environment_batch.md`. Verified on real V8 (Linux
  `40711526339`, Windows `40711548915`, commit `a00e140`, each wheel lane
  `1474 passed, 2 skipped`); see `docs/m11_24_28_report.md`.

- `M11-29` — **deterministic event-loop facade** — selected/frozen on
  `2026-10-29`: `tick` / `advance` / `run_until_idle` / `event_loop_time_ms`
  over timers and microtasks. Boundary:
  `docs/m11_29_event_loop_facade.md`. Verified on real V8 (Linux
  `40820152813`, Windows `40820163797`, commit `b211481`, each wheel lane
  `1495 passed, 2 skipped`); see `docs/m11_29_report.md`.

- `M11-30` — **rAF/idle integration into the event-loop facade** — selected and
  frozen on `2026-10-29`: fixed 16ms virtual frames, idle rounds when no
  timer/frame is due, and microtask checkpoints after every task. Boundary:
  `docs/m11_30_frame_idle_facade.md`. Verified on real V8 (Linux `40826630371`,
  Windows `40826634489`, commit `7dde955`, each wheel lane
  `1509 passed, 2 skipped`); see `docs/m11_30_report.md`.

- `M11-31` / `M11-32` — **virtual performance clock + minimal form validation**
  — selected/frozen on `2026-10-29` as one batch. M11-31 adds
  `performance.now()` / `timeOrigin` over the facade clock and rAF timestamps;
  M11-32 adds the bounded constraint-validation surface. Boundary:
  `docs/m11_31_32_perf_validation_batch.md`. Verified on real V8 (Linux
  `40831677507`, Windows `40831682182`, commit `a88b69d`, each wheel lane
  `1540 passed, 2 skipped`); see `docs/m11_31_32_report.md`.

- `M11-33` — **OS-backed Crypto random** — selected/frozen on `2026-10-29`:
  `crypto.getRandomValues()` / `randomUUID()` over the platform CSPRNG, with the
  runtime's single deliberate non-deterministic surface. Boundary:
  `docs/m11_33_crypto_random.md`. Verified on real V8 (Linux `40834145493`,
  Windows `40834153439`, commit `c9b2fb5`, each wheel lane
  `1553 passed, 2 skipped`); see `docs/m11_33_report.md`.

- `M11-34` — **CSS selector engine expansion** — selected/frozen on
  `2026-10-29`: selector lists, compound selectors, type/universal selectors,
  all four combinators, and attribute selectors shared by query/matches/closest.
  Boundary: `docs/m11_34_selector_engine.md`. Verified on real V8 (Linux
  `40855935052`, Windows `40855940659`, commit `49f8582`, each wheel lane
  `1565 passed, 2 skipped`); see `docs/m11_34_report.md`.

- `M11-35` — **BOM metadata completion** — selected/frozen on `2026-10-30`:
  window name/length/geometry/secure-context metadata, screen avail/orientation,
  and navigator touch/PDF/DNT/connection metadata; the environment grows to 36
  keys. Boundary: `docs/m11_35_bom_metadata.md`. Verified on real V8 (Linux
  `40990275470`, Windows `40990279247`, commit `aa23c57`, each wheel lane
  `1599 passed, 2 skipped`); see `docs/m11_35_report.md`.

- `M11-36` through `M11-40` — **BOM completion batch** — selected/frozen on
  `2026-10-30`: deterministic dialogs, performance entry timeline,
  `structuredClone`, single-context window metadata, and
  `scheduler.postTask`. Boundary:
  `docs/m11_36_40_bom_completion.md`. Verified on real V8 (Linux
  `40997424174`, Windows `40997427191`, commit `512117c`, each wheel lane
  `1617 passed, 2 skipped`); see `docs/m11_36_40_report.md`.

- `M11-41` through `M11-45` — **BOM viewport/media/device metadata** —
  selected/frozen on `2026-10-30`: static `visualViewport` + window flags,
  bounded `matchMedia`, deterministic `navigator.storage` /
  `navigator.permissions`, and empty legacy navigator metadata. Boundary:
  `docs/m11_41_45_bom_extras.md`. Verified on real V8 (Linux `41000182750`,
  Windows `41000186396`, commit `61abc3b`, each wheel lane
  `1626 passed, 2 skipped`); see `docs/m11_41_45_report.md`.

- `M11-46` — **`document.cookie`** — selected on `2026-11-02` as the first slice
  of the object-oriented common-API track (Document first): a deterministic
  per-Page in-memory jar with insertion/update ordering, `max-age` / epoch
  `expires` deletion, and access-trace get/set events; no HTTP integration or
  origin/path filtering. Boundary: `docs/m11_46_document_cookie.md`. Verified on
  real V8 (Linux `41479330002`, Windows `41479338268`, macOS arm64 fallback
  `41482460847`, tree `18f1f4b`, each wheel lane `1725 passed, 2 skipped`); see
  `docs/m11_46_report.md`. The selector follow-up was never numbered and
  remains deferred; UA-CH remains deliberately deferred.

- `M11-47` — **Document identity** — selected on `2026-11-02` as the second
  Document slice: writable `document.title` reflected into the first parsed
  `<title>`, plus read-only `documentURI` / `baseURI` (base URL),
  `defaultView` (the single global window), and `location` (the same
  `LocationHost` as the global). Boundary:
  `docs/m11_47_document_identity.md`. Verified on real V8 (Linux `41483937440`,
  Windows `41483943983`, macOS arm64 fallback `41485210986`, tree `cc1c47d`,
  each wheel lane `1731 passed, 2 skipped`); see `docs/m11_47_report.md`.

- `M11-48` — **Node foundation** — selected/approved on `2026-11-03`: first-
  class Text/Comment/DocumentFragment nodes, live `textContent`, node-kind-aware
  navigation/tree editing/selectors, and active `characterData` MutationObserver
  records. Boundary: `docs/m11_48_node_foundation.md`. Verified on real V8
  (Linux `41562778133`, Windows `41562781320`, macOS arm64 fallback
  `41563750355`, tree `3f4940f`, each wheel lane `1744 passed, 2 skipped`); see
  `docs/m11_48_report.md`. M11-49 (HTML string APIs + variadic string tree
  methods) is next.

- `M11-49` — **HTML string APIs and variadic tree methods** — selected/approved
  on `2026-11-03`: writable `innerHTML`/`outerHTML`, `insertAdjacent*`,
  `append`/`prepend`/`before`/`after`/`replaceWith`/`replaceChildren`, bounded
  entity decoding, and deterministic serialization. Boundary:
  `docs/m11_49_html_strings.md`. Verified on real V8 (Linux `41577570846`,
  Windows `41577574466`, macOS arm64 fallback `41578427318`, tree `52bafab`,
  each wheel lane `1756 passed, 2 skipped`); see `docs/m11_49_report.md`.
  At the user's direction, `document.write` + import/adopt was deferred behind
  the Window slice below.

- `M11-50` — **Window scroll / focus / UI completion** — selected on
  `2026-11-03` after the user paused Document work and asked for Window API
  completion. Deterministic, layout-free surface only: read-only
  `scrollX`/`scrollY`/`pageXOffset`/`pageYOffset` (always `0`), no-op
  `scroll`/`scrollTo`/`scrollBy`, `focus`/`blur`, `moveBy`/`moveTo`/
  `resizeBy`/`resizeTo`, and `stop`, writable per-document `window.status`,
  read-only BarProp `{visible: true}` metadata, and the `clientInformation`
  alias of `navigator`. The scroll/stubs deliberately do not introduce a
  virtual scroll position or layout engine. Boundary:
  `docs/m11_50_window_completion.md`. Verified on real V8 (Linux `41597535300`,
  Windows `41597541345`, macOS arm64 fallback `41598354469`, tree `6d2250e`,
  each wheel lane `1766 passed, 2 skipped`); see `docs/m11_50_report.md`.

- **Priority rebalance — Window above Document (`2026-11-03`)** — at the user's
  direction, Window work is now the active common-API track and Document
  continuation is lower priority. Window slices come next; `document.write` /
  import-adopt and the remaining Document gaps move behind them. This reorders
  the roadmap in `docs/next_tasks.md` and `docs/current_status.md` without
  changing any delivered surface.

- `M11-51` — **Window event handler attributes** — selected on `2026-11-03` as
  the first Window slice after the priority rebalance: a bounded set of IDL
  `window.on*` accessors (`onload`, `onerror`, `onmessage`, lifecycle/messaging
  names), install/replace/clear semantics, post-listener invocation at target
  and during bubbling, `return false` cancellation, swallowed handler
  exceptions, and generation-scoped teardown. Boundary:
  `docs/m11_51_window_event_handlers.md`. Verified on real V8 (Linux
  `41612087122`, Windows `41612092772`, macOS arm64 fallback `41613300180`,
  tree `34b119b`, each wheel lane `1777 passed, 2 skipped`); see
  `docs/m11_51_report.md`. The first attempt (`2924367`) used `on<type>` as the
  handler key while dispatch looked up `<type>`; `34b119b` normalized the key.
  Document `write`/import-adopt remain later.

- `M11-52` — **Window messaging** — selected on `2026-11-03` as the next
  Window-first slice: `window.postMessage` with synchronous structured cloning,
  bounded target origins (own origin / `*` / `/`; other values drop),
  asynchronous FIFO delivery through the timer queue, and a `MessageEvent`
  subclass (`data` / `origin` / `lastEventId` / `source` / `ports`). The
  bootstrap captures the original `structuredClone` / `MessageEvent` /
  `setTimeout` and deletes its hidden natives; calls are watchable. No
  iframes, workers, transferables, or cross-window delivery. Boundary:
  `docs/m11_52_window_messaging.md`. Verified on real V8 (Linux `41620346617`,
  Windows `41620356968`, macOS arm64 fallback `41621413284`, tree `bc00040`,
  each wheel lane `1787 passed, 2 skipped`); see `docs/m11_52_report.md`.

A related question this slice raises: the runtime still has **four** independent
legacy manual pumps (`run_timers` / `run_jobs` / `run_animation_frame` /
`run_idle_callbacks`). M11-29 composed timers + microtasks, M11-30 added rAF/idle,
and M11-31 exposes the same virtual clock to JS; the legacy pumps remain valid
but are intentionally not a single coherent timeline with the facade. A **real**
clock, automatic loop, and background execution remain open design questions —
see `docs/m11_3_report.md` "Open questions".

### B. Should `Page` gain a unified public contract document?

Not yet decided. `docs/runtime_surface.md` (added `2026-08-06`) now indexes the `Page`
surface but is explicitly **not** a contract — it freezes nothing. So the choice
stands: keep the milestone-summary approach, or promote a single frozen `Page`
contract alongside `api_contract.md`.

### C. Should Windows become a first-class release target again?

Build and CI support exist in some form, but release priority should be confirmed
before major platform-specific investment.
