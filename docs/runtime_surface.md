# iv8-runtime Runtime Surface Index

**Latest verified stable build · `liv8 1.2.1` · 2026-12-13**

Page host installation failures dispose the new generation and report the failing stage or original JS error. User script errors preserve the partial document. Timer, animation and idle queues belong to one Page generation. Debug batches retain up to 16,384 synchronous records with separate 8 MiB synchronous and asynchronous payload budgets. Excess records are dropped and counted. Public Python signatures and JS APIs are unchanged.

Build `64a061ac2258da0d443558b2e855d8ca0bad5ed3`, tree `829acfd1d34ad327a78bb6885aaf789a8a05d557`.
See [scope](runtime_1_2_0.md), [runs, artifacts and checksums](release_1_2_1.md) and [downloads](https://github.com/pakeli/iv8-runtime/releases/tag/v1.2.1).

**Previous verified stable build · `liv8 1.1.0` · 2026-12-12**

All twelve V8-linked wheels from `d1470923e5ecca4beae6d43d7459ebca89341483` (tree `7baf5da605e071c64e8a8a7b15e2db55891a17db`) passed the 1523-test gate. Each Linux x86-64 and local macOS arm64 lane passed 3898 tests with 2 skips. Each Windows x64 lane passed 3896 with 4 skips. The 16 V8-free jobs and the Linux V8 check passed. See [matrix, run IDs, artifact IDs and hashes](release_1_1_0.md), [1.0.8 freeze review](release_1_0_8_freeze.md) and [GitHub Releases](https://github.com/pakeli/iv8-runtime/releases/tag/v1.1.0).

**MON-A5 passed local verification on 2026-12-12 with `liv8 1.0.8`.** Debug output prefixes API operations with one-based user source locations. Confirmed missing reads, write attempts and failures display up to five user frames, with repeated stacks shown once per batch. On macOS arm64 with CPython 3.11.18 the 25 new cases passed. Focused checks had 1630 passes and 1 skip, the move audit had 83 passes, and the full suite had 3898 passes and 2 skips. The freeze report above covers all 12 combinations of platform and interpreter. See [scope, measurements and receipts](mon_a5_access_locations.md).

**MON-A4 passed local verification on 2026-12-12 with `liv8 1.0.7`.** Debug logs link host Promise results to their original accesses and report asynchronous callback failures and outstanding rejections. On macOS arm64 with CPython 3.11.18, 32 MON-A4 cases passed, the focused suite had 1158 passes and 1 skip, the move audit had 83 passes, and the full suite had 3873 passes and 2 skips. Cross-platform release verification is pending. See [MON-A4 scope and receipts](mon_a4_async_monitoring.md).

**MON-A3 passed local verification on 2026-12-12 with `liv8 1.0.6`.** Debug mode records symbol protocol reads, additional invalid native receivers and read-only write attempts. The macOS arm64 CPython 3.11.18 suite passed 3841 tests with 2 V8-free checks skipped. Focused tests passed 947 with 1 skip, including 48 MON-A3 cases. All 83 move-audit tests passed. Cross-platform release verification is pending. See [scope and receipts](mon_a3_protocols_and_attempts.md).

**Local rollback baseline `v1.0.4` on 2026-12-12** points to `626f3fa` on `codex/bom-10-crypto-storage`. The MON-A2 review repairs cover History state graphs, getter receivers, clone keys, vibration, hasOwnProperty, temporary trace identities and M1 conversion. The macOS arm64 CPython 3.11.18 wheel passed 509 focused tests with 1 skip, 83 move-audit tests and 3793 full-suite tests with 2 skips. Cross-platform release verification is pending. See [scope and build receipts](mon_a2_review_repairs.md).

Since 1.0.4, debug History prepares state with a depth-first work stack and an 8192-level guard before V8 serialization. The existing structured clone depth bound remains 512. Accessors see their public receiver. Snapshot identity tokens follow handler reachability, and the M1 conversion rules apply to scalar, nested and retained values.

**Previous local candidate (`2026-12-11`): `liv8 1.0.2` (`MON-A2` secondary field and index read tracing on host-returned arrays and dictionaries; working-tree candidate above committed `1.0.1`).** Isolated macOS arm64/CPython 3.11.18 wheel (`94fc157545dda5fefdcaeb489623c2c62b439f4684c09d4e195cd3b05309d985`) passes **318 focused, 83 move-audit, and 3759 passed, 2 skipped full**; all 205 build inputs match `data/mon-a2-2026-12-11/source-manifest.json`. Cross-platform release lanes remain pending; browser runtime capabilities are unchanged (`mode="debug"` monitoring only). See [MON-A2 scope and receipts](mon_a2_returned_structure_tracing.md).

**Previous locally verified committed baseline (`2026-12-11`): `liv8 1.0.1` (`595171d072cc91b52b0a2043b9a705b74d4772ce`, `MON-A1` existence and structural query tracing).** Isolated macOS arm64/CPython 3.11.18 wheel (`050d4ae9c9b055ff7a997df093c16baaaa5fa464ec44d3a7f1265ce2abaaef5e`) passes **278 focused, 83 move-audit, and 3756 passed, 2 skipped full**; all 205 build inputs match `data/mon-a1-2026-12-11/source-manifest.json`. See [MON-A1 scope and receipts](mon_a1_existence_and_structural_queries.md).

**Previous locally verified committed baseline (`2026-12-11`): `liv8 1.0.0` (`d98974fbb6007b59104c4dbb780f5e5513b67cb0`, promotes the 2026-12-06 `window.frameElement` descriptor repair).** Chrome 158 reference, 97 focused tests, 83 move-audit tests, and the full macOS arm64/CPython 3.11 suite (3751 passed, 2 skipped) pass in an isolated `1.0.0` wheel installation; all 205 build inputs match `data/liv8-1.0.0-2026-12-11/source-manifest.json`. Other platform/ABI release lanes remain pending. Child realms and networking remain outside scope. See [scope, source and install evidence](frame_element_descriptor.md).


**Pre-master review (`2026-12-05`):** no surface changes. Existing liv8 0.0.2 build inputs match the recorded wheel; macOS arm64/CPython 3.11 full regression **3747 passed, 2 skipped**. This does not complete remaining release lanes. Evidence: `docs/liv8_package_rename.md`, pre-master review section.

**Windows CPython 3.11 wheel verified (`2026-12-03`): `liv8 0.0.2`, x64.** Same 205 build inputs as the macOS 0.0.2 wheel; fixed snapshot `a36893f` / tree `1957f31`. Hosted run `47080405918`, artifact `15706621536`: **52 focused passed, 1 skipped; 1372 release-gate passed; 3745 passed, 4 skipped full**. Repaired wheel downloaded and source/PE/ABI/RECORD/license/DLL hashes verified. Other ABI/Linux release lanes remain pending. Source, wheel hash and install receipt: `docs/liv8_windows_cp311.md`.

**Python packaging update (`2026-12-03`): `liv8 0.0.2`, locally verified on macOS arm64/CPython 3.11.18 (52 focused passed, 1 skipped; 3747 passed, 2 skipped full); cross-platform release pending.** The public Python import root is now `liv8` (including `liv8.Page`, `liv8.JSContext`, exceptions and `JSUndefined`); no `iv8` alias is shipped. This rename adds no browser API or runtime capability. Browser profile defaults, `iv8.console`, native namespaces and historical artifacts retain their prior identifiers. Boundary and validation: `docs/liv8_package_rename.md`.

## Local addition: PerformanceObserver (2026-12-02)

Native `PerformanceObserver` and `PerformanceObserverEntryList` expose
browser-derived constructors, methods, descriptors and brands. Existing
`performance.mark`/`measure` entries support asynchronous batched observation,
buffered single-type registration, multiple-type replacement, draining,
disconnect and entry-list queries. Delivery uses the Page's internal task pump,
not synchronous calls or V8 microtasks. The stable frozen supportedEntryTypes
array contains only mark/measure; no resource, navigation or rendering timing is
invented. Local verification: 46 focused; 3744 passed, 2 skipped full. Boundary,
browser fixtures and remaining ISBNdb blockers: `docs/performance_observer.md`.

**Latest locally verified candidate (`2026-11-29`): native navigator plugin/MIME collections; cross-platform release verification pending.** navigator.plugins and navigator.mimeTypes now return stable native PluginArray/MimeTypeArray objects. The existing pdfViewerEnabled=false default selects empty collections; true selects five PDF plugins and two MIME types. Native interfaces, indexed/named lookup, methods, identity, mutation, prototype/receiver rules and fresh MIME GC follow Chrome 158 enabled/disabled references. Truthy refresh records a reload intent only. macOS arm64/Python 3.11.18: **181 focused passed, 1 skipped; 3712 passed, 2 skipped full; 43 move-audit passed**. This working-tree candidate includes the earlier logging/XHR work. Scope, source hashes and artifact evidence: `docs/plugin_collections.md`.

**Previous locally verified candidate (`2026-11-29`): native Plugin interface.** The global Plugin interface now matches Chrome 158 native constructor/prototype shape, descriptors, readonly getters, item/namedItem methods, illegal construction/receiver errors and the original Array.values iterator. Plugin instances and PluginArray/MimeType collections are separate work; navigator.plugins/mimeTypes remain frozen empty arrays. macOS arm64/Python 3.11.18: **155 focused passed; 3684 passed, 2 skipped full; 43 move-audit passed**. This working-tree candidate retains the earlier logging and XHR fixes. Browser reference, current boundary, follow-up collection design and artifact evidence: `docs/plugin_interface.md`.

**Previous locally verified candidate (`2026-11-29`): debug-only intrinsic toString monitoring.** Default/explicit prod preserves the two original V8 toString functions; only debug installs their monitoring Proxies before user code and across reloads. Direct Inspector checks confirm native functions without Proxy internals in prod, and Proxy entries with normal logs in debug. JS results/shape, Page isolation, cached debug aliases and user overrides remain protected. macOS arm64/Python 3.11.18: **154 focused passed; 3673 passed, 2 skipped full**. The working-tree candidate includes the earlier XHR and API-value output changes. Scope, source hashes and wheel evidence: `docs/debug_only_to_string.md`.

**Previous locally verified candidate (`2026-11-29`): XHR constructor prototype lookup repair.** XMLHttpRequest now reuses the prototype V8 already selected for its constructor receiver, preventing a second `newTarget.prototype` read, extra side effects, wrong prototype selection or a spurious exception. Chrome 158 reference also verifies non-object fallback to `Object.prototype` while retaining native XHR branding. New regressions: old wheel **10 failed / 2 passed**, repaired wheel **12 passed**; existing XHR/Web IDL checks **183 passed**. Full macOS arm64/Python 3.11.18 suite: **3661 passed, 2 skipped**. The native extension is rebuilt against the same pinned V8. This working-tree candidate includes the earlier API-value log refinement; contract, reference and artifact evidence: `docs/xhr_new_target.md`.

**Previous locally verified candidate (`2026-11-28`): API activity and iv8 return values.** The user requests simple execution logs and declines missing-API diagnosis/classification. After committing constructor-only mode as `c1a2ec8`, the current output change prints confirmed absent property reads as `undefined` and known method references as `<Function>`. Existing values, exceptions and native host-type labels remain intact. macOS arm64/Python 3.11.18 wheel: **272 focused passed; 3649 passed, 2 skipped full**. The native binary is unchanged. This output refinement is a working-tree candidate; contract and exact source/wheel evidence: `docs/mode_output_values.md`.

**Previous locally verified candidate (`2026-11-28`): constructor-only Page logging, committed as `c1a2ec8`.** `Page(environment=None, *, mode="prod")` is the only public mode configuration. Debug records and prints load/eval/pump API activity, including calls before the first load and entries preceding script errors; mode persists across reloads. `load(mode=...)` is removed without an alias and raises `TypeError` before page changes. Default/prod is quiet. Fresh macOS arm64/Python 3.11.18 wheel: **741 focused passed; 3646 passed, 2 skipped full**. V8-free constructor/import/scope checks: **47 passed, 1 skipped**. This change was locally verified on base `4725e9f` and then committed as `c1a2ec8`; the native binary is unchanged and earlier cross-platform release runs do not certify this Python API change. Contract, source hashes and wheel evidence: `docs/page_constructor_mode.md`.

**Previous locally verified candidate (`2026-11-28`): mode-only logging with concrete native host types.** The public manual Page trace-control/read/report family remains removed. Mode debug/prod is the access-log entry point, now rendering known native values as `<HTMLDocument>`, `<Navigator>`, `<HTMLDivElement>`, etc. Optional type metadata comes only from direct native backings; no JS constructor/tag getters, object enumeration or Proxy unwrapping is performed. Unknown objects retain generic markers, and existing internal summary kinds are unchanged. The priority macOS arm64/Python 3.11.18 wheel from source `2a83885` (runtime `c1bcf74`) passes **334 focused tests; 3608 passed, 2 skipped full** in an isolated installation. The preceding Python 3.13.5 build passed the same checks. The build reuses pinned V8 15.0.245.19; fixed-source build evidence is in `docs/mode_host_type_labels.md`. The preceding mode-only V8-free smoke passed 11/1; cross-platform validation of the combined change remains pending. Contracts/evidence: `docs/mode_only_logging.md`, `docs/mode_only_logging_report.md`, `docs/mode_host_type_labels.md`. Latest cross-platform runtime remains d475309 and CI-runner verification c143dee; neither certifies these changes.

**Ordinary CI runner repair verified (`2026-11-28`).** Source `c143deef1c151660c274a10243bd4f87fe95126c` / tree `016b92d34b1c1119da0853331dc42f431d57672a` replaces retired/unsupported Mac labels with required `macos-15` arm64 and supplementary `macos-15-intel`, explicitly selects/checks Python architecture, and forces V8-free builds with cross-shell-safe settings. Ordinary CI `46104162652` passes **16/16 actual jobs**: Linux and both Mac families each **554 passed, 3052 skipped**, Windows each **552 passed, 3054 skipped**, across Python 3.11–3.14. V8 CI `46104162581` passes **83 audit / 1375 gate / 3604 passed, 2 skipped**. Branch protection and required context are unchanged. Runtime/test/release-build inputs remain those of the verified BOM-10 candidate below; the earlier ordinary CI limitation is resolved on this branch. Evidence and first-attempt PowerShell failure: `docs/ci_macos_runner_repair.md`.

**Latest selected cross-platform release-verified candidate (`2026-11-28`): BOM-09/BOM-10 bounded runtime.** Fixed source `d4753090cdc3b4d3a24cf5595bf87702691d02a8` / tree `564aafddd7d8bb2f33042f209b0564ae6fa403af` passes all **12 selected Python 3.11–3.14 lanes**: local macOS arm64 first, then hosted Linux x64 and Windows x64. Every lane passes the **46-module / 1375-test gate**; full Mac/Linux are **3604 passed, 2 skipped**, Windows **3602 passed, 4 skipped**. All **5 hosted artifact ZIPs and 12 wheels** pass source/ABI/native/RECORD/hash/license checks, including strictly validated Windows delvewheel repair. Runs: Linux `46039694818`, Windows `46039702056`, V8 CI `46037969479` (**83 audit / 1375 gate / 3604 passed, 2 skipped**). Pinned V8 15.0.245.19 caches are reused; TF-PSA-Crypto 1.1.2 remains hash-pinned. At release capture, ordinary hosted macOS V8-free CI had unsupported/queued runner states; the subsequent c143dee maintenance record above resolves them with actual hosted execution. Runtime limits remain unchanged (digest and virtual directory/empty-file operations; writes/streams/move and other key operations unsupported). Shared SDK remains BIND-01; no version tag or PR merge. Full fixed-source, run and artifact evidence: `docs/bom_10_release_report.md`.

**Previous local acceptance (`2026-11-28`): BOM-10 virtual storage plus digest.** Native secure StorageManager/FileSystem handle interfaces now support getDirectory, virtual directory/empty-file creation, lookup, removal, resolve/isSameEntry, permission methods, snapshot async iteration and internal File snapshots. Page-owned origin partitions preserve same-origin reload contents while invalidating old wrappers, isolate Pages/origins, and clear on disposal; ephemeral wrappers are GC-reclaimed. Browser comparisons cover path identity after recreation, USV/NUL names, errors, native shape and monitoring. Secure Crypto has **3/3** entry names and StorageManager **4/4**; name coverage is distinct from full execution. Writes/streams/move and the 16 non-digest SubtleCrypto operations remain explicit unsupported profiles. Fresh wheel: **96 focused passed; 3604 passed, 2 skipped full**. Three additional storage-tree receipts repeat **3/3**; all three release entry points share **46 focused modules**. Evidence, working-tree hashes and profile limits: `docs/bom_10_storage_report.md`; boundary: `docs/bom_10_storage.md`. The later fixed-source release report above completes its selected 12-lane validation. Writable streams/move and key algorithms remain separate slices; shared SDK remains BIND-01.

**Previous locally verified slice (`2026-11-27`): BOM-10 digest.** Native Crypto/SubtleCrypto/CryptoKey shapes, secure gating, real SHA-1/256/384/512 digest and native `SubtleCrypto.supports` now use pinned TF-PSA-Crypto 1.1.2 (portable SHA-only C build). Secure crypto membership is **3/3**, but only digest executes WebCrypto: the other 16 native operations reject an explicit unsupported profile; key instances and `navigator.storage.getDirectory` were unimplemented in that digest-only slice. Browser-derived random errors/receivers, argument conversion and snapshots, GIL, lifecycle and tracing are covered. Fresh wheel: **144 focused passed; 3577 passed, 2 skipped full**. Nine reference receipts include static supports and edge cases; V8-free smoke and backend hash/vector checks pass. Source hashes, wheel hashes and limits: `docs/bom_10_digest_report.md`; backend/pin: `docs/bom_10_digest_backend.md`; contract: `docs/bom_10_digest.md`. At that stage storage was still pending; the separate storage report now supersedes it for the latest local candidate. Cross-platform release verification remains pending.

**Previous locally validated candidate (`2026-11-27`, cross-platform release verification pending): BOM-09 completes Performance (`22/22`), Console (`25/25`), and Scheduler (`2/2`).** Branch `codex/bom-09-related-bom` upgrades `performance` to a native `Performance` `EventTarget` host (`22/22` members) with `PerformanceEntry`, `PerformanceMark` (constructible), `PerformanceMeasure`, `PerformanceNavigation`, `PerformanceTiming`, `EventCounts`, and private `MemoryInfo` (deterministic offline timing/heap constants, structured-cloned `detail`, and weak-wrapper GC reclamation for entry hosts); completes `console` (`25/25` with `context`, `createTask`, `memory` accessor, `Symbol.toStringTag = "console"`, and Chrome 158 own-key order/arities); replaces the `M11-40` JS `scheduler` shim with native `Scheduler` (`postTask` + `yield`), `TaskController`, `TaskSignal` (`TaskSignal.any` + transitive priority propagation), and `TaskPriorityChangeEvent` over 6-level priority-ranked deterministic scheduling with V8 continuation-preserved `yield()` attribution and `AbortSignal` cancellation; and releases the Python GIL during deep `to_py` V8 traversal. Local macOS arm64 / Python 3.13 passes **8 BOM-09 focused**, **43 move-audit**, and **3491 passed, 2 skipped** full-suite tests; 12-lane cross-platform release validation remains pending alongside `BOM-10`. Scope/evidence: `docs/bom_09_related_bom.md`, `docs/bom_09_related_bom_report.md`, `docs/bom_09_api_delta.json`.

**Previous cross-platform release-verified candidate (`2026-11-26`): BOM-04..BOM-08 complete Navigator (`70/70`) and Observable/`EventTarget.prototype.when`.** Fixed runtime `3cc59b336676b5ce430f668646861eca5e359f8a` / tree `0fe758ea9a74679774280988b22597b4713a1c8e` completes all 35 remaining `Navigator` APIs (`35/70 -> 70/70` secure, `33/70 -> 38/70` insecure/opaque) across `BOM-04`..`BOM-07` and native `Observable`, `Subscriber`, `AbortController`, `AbortSignal`, and `EventTarget.prototype.when` in `BOM-08` (`navigator.connection` `9/9`, `screen.orientation` `9/9`, `visualViewport` `14/14`, inherited `window.when`). Each batch was independently reviewed by Codex CLI and verified against headless Chrome `158.0.8127.88`. All 12 selected Python 3.11–3.14 lanes pass: local macOS arm64 first, then hosted Linux x64 and Windows x64. Every lane passes the **42-module / 1257-test gate** (**32 new pytest cases**); full Mac/Linux are **3483 passed, 2 skipped**, Windows **3481 passed, 4 skipped**. All five hosted ZIPs (`15125369259`, `15125461652`, `15125761278`, `15126235377`, `15125606444`) and 12 wheels are collected and hash/CRC/ABI/native/RECORD verified. V8 `15.0.245.19` engines are reused; native extensions/wheels are rebuilt. Runs: Linux `45835448535`, Windows `45835458516`, push V8 CI `45835443187` (**83 audit / 1257 gate / 3483 passed, 2 skipped**). Shared SDK remains BIND-01; no shared installation, PR merge, or version tag publication is performed. Scope/evidence: `docs/bom_04_navigator_methods.md`..`docs/bom_08_observable_when.md`, `docs/bom_04_navigator_methods_report.md`..`docs/bom_08_observable_when_report.md`, `docs/bom_08_release_report.md`.

**Previous implemented/validated candidate (`2026-11-21`): BOM-03 native legacy quota.** Fixed runtime `4cbab176ec8105d5d0545f61335c6600d9db8830` / tree `c76e926f74a7bcc1995ed697d0841a3950195a65` passes all 12 selected Python 3.11–3.14 lanes: local Mac first, then hosted Linux/Windows. Every lane passes the **37-module / 1225-test gate**; full Mac/Linux are **3451 passed, 2 skipped**, Windows **3449 passed, 4 skipped**. All five hosted ZIPs and 12 wheels are collected and hash/CRC/ABI/native/RECORD verified. V8 15.0.245.19 engines are reused; native extensions/wheels are rebuilt. Runs: Linux `44769697781`, Windows `44769706158`; push/PR V8 CI `44722569894` / `44722637832` also pass. Navigator remains **35/70** with **118 new tests**. PR #34 is ready for review above unmerged PR #33. This batch does not install the shared SDK or publish a version. Scope/evidence: `docs/bom_03_legacy_quota.md`, `docs/bom_03_legacy_quota_report.md`, `docs/bom_03_api_delta.json`, `docs/bom_03_release_report.md`.

**Previous implemented/validated candidate (`2026-11-19`): BOM-02.** Native secure getInstalledRelatedApps and inactive-profile vibrate raise Navigator secure-reference membership to **34/70**. Local Mac Python 3.11–3.14 wheels are validated before hosted Linux/Windows; all 12 selected lanes pass the **36-module / 1107-test gate**. Full Mac/Linux: **3333 passed, 2 skipped**; Windows: **3331 passed, 4 skipped**. There are **190 new tests**. Runtime code is `1dff793c5349206976dcb575d761c8331732da6e` / tree `3f7e18f50a7e17abf9fed27be7e57cc0aec6f01f`; Windows uses checkout-fix `d97412dcd97df4ababba40fa55b1c7c92888b3b4` / tree `57ad2e7f7a3c059c34cdc7fa8b2e8baa8a267d78`, differing only by .gitattributes with all 431 canonical runtime/test/build/workflow inputs unchanged. Both commits pass V8 source CI; all five remote ZIPs and 12 wheels are collected and verified. Generated diagnostic object-label differences under modified prototype metadata remain explicit. Baseline PR #32 is merged; BOM-02 is draft PR #33. Shared SDK remains BIND-01. Boundary/report/delta/release evidence: `docs/bom_02_navigator.md`, `docs/bom_02_navigator_report.md`, `docs/bom_02_api_delta.json`, `docs/bom_02_release_report.md`.

**Build order (`2026-11-28`, user direction): macOS arm64 / Python 3.11 first.** Build and validate the local Python 3.11 wheel before other ABI targets. For a full release matrix, complete the local macOS Python 3.11–3.14 wheels before dispatching Linux/Windows release builds. Hosted macOS is supplementary while runner capacity is unreliable; preserve its actual result separately. Reuse only matching pinned V8 caches, rebuild the extension/wheels, and record source/ABI/hash/test evidence.

**Historical BOM priority on 2026-11-17, before MON-A3 resumed iterator monitoring.** Continue Navigator and existing BOM subobjects under `docs/bom_coverage_plan.md`. BOM-01 selects offline getGamepads/scheduling and connection/orientation/viewport native event foundations; boundary: `docs/bom_01_capabilities.md`. Existing monitoring regressions stay protected. This priority change does not mark remaining API observation or cross-platform release/deployment complete.

**Previous implemented/validated candidate (`2026-11-17`): BOM-01, source `6839c9ab4fec026cedf24b4de351c81c6e7d92e6` / tree `7d5f85f379b0f797b8512f8d318aa104183b4975`.** PR #32 includes native getGamepads/Scheduling and connection/orientation/viewport event foundations. All 12 Python 3.11–3.14 lanes pass the **917-test gate**: Linux/Windows are hosted; macOS arm64 uses local fallback after hosted runner acquisition failed before any code executed. Full Linux/macOS: **3143 passed, 2 skipped**; Windows: **3141 passed, 4 skipped**. Both source V8 CI checks pass **83 audit / 917 gate / 3143 passed, 2 skipped**; merge-snapshot identity remains separate. No merge, tag or shared SDK replacement. Hosted Mac failure stays explicit, and the latest fully hosted release matrix remains aa72e50. Scope/evidence: `docs/bom_01_capabilities.md`, `docs/bom_01_capabilities_report.md`, `docs/bom_01_release_report.md`.

**Previous implemented/local acceptance (`2026-11-17`): TAG-MON-01 native Symbol.toStringTag reads; full release pending.** Existing interface/collection/namespace/CSS/Battery/Quota tag definitions now record direct and Reflect.get reads through native data hooks, preserving values/data flags/owners/key order. Optional `member_kind="symbol"` makes real `[Symbol.toStringTag]` distinct from same-named strings. Ordinary object-toString tag lookup stays quiet; actual JS/native-bound callback reads retain provenance. Unknown dynamic Proxy metadata uses conservative attribution and can retain an extra GET, without extra getter/trap calls. **34 new cases**, **167 focused passed**, **823 release-focused passed**, full fresh-installed macOS arm64 / Python 3.11 wheel **3049 passed, 2 skipped**. PR #32 updated; no shared SDK replacement. Boundary/evidence: `docs/symbol_to_string_tag_monitoring.md` / `docs/symbol_to_string_tag_monitoring_report.md`.

**Previous local acceptance (`2026-11-17`): toString receiver metadata and explicit text invocation; full release pending.** Intrinsic CALL entries now carry raw `receiver_summary` and optional direct native-host `receiver_label`, captured before observer mapping. Text normalizes `.call(this, ...extraArgs)` to avoid confusing entrypoint and receiver; actual argument counts are unchanged. No function name/tag/constructor getters or user-Proxy unwrapping are used; saved reports without receiver fields retain their old text. **41 new cases**, **133 focused passed**, **789 release-focused passed**, full fresh-installed macOS arm64 / Python 3.11 wheel **3015 passed, 2 skipped**. PR #32 updated; no shared SDK replacement. Boundary/evidence: `docs/to_string_monitoring.md` / `docs/to_string_receivers_report.md`.

**Previous local acceptance (`2026-11-17`): TOSTRING-MON-01 intrinsic detection calls; full release pending.** Function.prototype.toString and Object.prototype.toString now emit completed host_object CALL entries, including cached/direct/call/apply/bind/Reflect.apply forms, full source strings and synchronous failures. Original V8 algorithms preserve strict receivers, user Proxy behavior and getter/error identity. Native Proxy interposers preserve standard JS shape; Inspector/internal-kind and pristine cross-Realm transparency are explicitly not claimed. **35 new cases**, **748 release-focused passed**, full installed macOS arm64/Python 3.11 wheel **2974 passed, 2 skipped**. PR #32 updated; shared SDK remains BIND-01. Boundary/evidence: `docs/to_string_monitoring.md` / `docs/to_string_monitoring_report.md`.

**Previous local acceptance (`2026-11-16`): complete trace strings and arguments; full release pending.** Script URLs and other string GET/SET/argument/return values are retained completely, including values beyond 4096 bytes; all argument positions are logged. Debug and manual text/raw reads share this capture, prod stays silent. A full-string coverage marker preserves saved legacy truncation semantics, including ambiguous literal ellipses. Objects remain type-only, exception/event limits remain unchanged, and no extra user getter/coercion runs. **6 new cases**, **154 focused passed**, **713 release-focused passed**, full macOS arm64/Python 3.13 **2939 passed, 2 skipped**. PR #32 is updated; shared SDK remains BIND-01. Boundary/evidence: `docs/access_trace_text.md` / `docs/full_trace_values_report.md`.

**Previous local acceptance (`2026-11-16`): XHR-01 native interface shape and monitoring; full release pending.** Native XMLHttpRequest now constructs with a stable Upload and browser-derived EventTarget inheritance, constants, descriptors, native functions and eager prototype order. Request methods are inert placeholders: `send` returns undefined and debug prints safe parameters; prod stays silent. No HTTP, state transitions, responses or automatic transfer events. **62 new tests**, **643 release-focused passed**, full macOS arm64/Python 3.13 **2933 passed, 2 skipped**. This slice updates PR #32; shared SDK remains BIND-01. Scope/evidence: `docs/xml_http_request_shape.md` / `docs/xml_http_request_shape_report.md`.

**Previous local acceptance (`2026-11-16`): MutationRecord field tracing; release pending.** The nine existing plain-object record fields now record completed GET/SET entries with per-record generation identity, including cached-before-start and async delivery. Original values/data flags/node/array identity and initialization setter behavior are preserved; internal materialization stays quiet. **23 new tests**, **581 release-focused passed**, full macOS arm64/Python 3.13 **2871 passed, 2 skipped**. This slice updates PR #32 without new browser APIs or SDK replacement. Array length/index, Symbol/reflection and other returned objects remain open. Boundary/report: `docs/mutation_record_monitoring.md` / `docs/mutation_record_monitoring_report.md`.

**Previous local acceptance (`2026-11-16`): generic binding references and receiver rejections; release pending.** Direct generic prototype method references now record completed GETs on their defining prototypes, while canonical instance METHOD/CALL identity and folding stay unchanged. Generic native method/getter/setter brand failures record failed CALL/GET/SET before the original Illegal invocation without parameter coercion. **36 new tests**, **558 release-focused passed**, full macOS arm64/Python 3.13 **2848 passed, 2 skipped**. Existing origin filtering and native shapes remain intact. This batch updates PR #32; prior release/fallback records below remain their verified fixed sources. Symbol/query, independent callback and returned-structure gaps remain separate, and shared SDK stays BIND-01. Boundary/report: `docs/generic_binding_monitoring.md` / `docs/generic_binding_monitoring_report.md`.

**Latest implemented/validated candidate (`2026-11-16`): user-origin tracing, source `4c777f78e535d54a003a297c029d9fc87ce20950` / tree `6184c309a03437de7bb13774a0bdf8008ba198cf`.** Empty debug loads are silent and `window.location.href` prints exactly three gets. **40 origin tests** are included in the **24-module / 522-test gate**. Linux/Windows hosted builds pass Python 3.11–3.14; macOS arm64 passes the same four-version build/installed-wheel gate/full suite locally after GitHub failed to acquire a macOS runner. Full Linux/macOS are **2812 passed, 2 skipped**, Windows **2810 passed, 4 skipped**. All 12 wheels are collected and verified. The hosted macOS attempt did not execute code and is not green; the last fully hosted release matrix remains `aa72e50` below. PR #32 remains unmerged; shared SDK deployment stays BIND-01 and strict API coverage gaps remain open. Scope/results/fallback evidence: `docs/access_trace_origins.md` / `docs/access_trace_origins_report.md`.

**Latest release-verified candidate (`2026-11-16`): ENV-MON-01 + Page debug/prod modes, PR #32.** Fixed build source `aa72e50f29bd2d1f472bad87a4038eb09086854b` (tree `3f07dc72a09b78f97f74924ecd3f15b2cb0624cd`) passes all 12 V8-linked release lanes, Python 3.11–3.14 on Linux x64, Windows x64 and macOS arm64. Every lane passes the **482-test focused gate**; full Linux/macOS are **2772 passed, 2 skipped**, Windows **2770 passed, 4 skipped**. Runs: Linux `43822383750`, Windows `43822388334`, macOS `43822440892`. Matching V8 15.0.245.19 engine caches were reused and extensions/wheels rebuilt. All 9 artifact archives and 12 wheels are downloaded and SHA-256/CRC/tag verified; the temporary macOS helper is restored and its original bytes verified. **Strict API-use observation remains incomplete**: documented prototype, invalid-receiver, symbol/query and returned-object gaps stay open. PR remains unmerged, with no tag publication or shared SDK replacement; deployed SDK remains BIND-01. Full evidence: `docs/monitoring_release_report.md`.

**Previous local acceptance (`2026-11-16`): Page load monitoring modes; now included in the verified candidate above.** `Page.load(..., mode="debug")` starts unfiltered access tracing before user scripts and automatically prints/consumes readable logs after load, eval and every event-loop pump. `mode="prod"` stops/clears access tracing; omission preserves existing manual use and active debug across reloads. A per-Page guard covers execution, output and mode/trace controls so competing threads cannot drain unfinished completion metadata. Debug uses `sys.maxsize` as the per-call ceiling instead of the manual 10,000-event default. macOS arm64/Python 3.13 acceptance: **57 new mode tests**, **328 focused passed**, full **2772 passed, 2 skipped**. This Python usability layer relies on the existing local ENV-MON-01 native candidate; the API coverage audit's prototype/invalid-receiver/symbol/query/returned-object gaps remain open. The user now authorizes a PR and V8-linked release builds; progress/source evidence is tracked in `docs/monitoring_release_report.md`. Shared SDK replacement remains outside this request. Boundary/report: `docs/page_monitoring_modes.md` / `docs/page_monitoring_modes_report.md`.

**Previous local acceptance (`2026-11-15`): History parent-entry tracing; release pending.** The user reproduction `start_access_trace(); eval("window.history"); stop; read(format="text")` exposed an untraced native global getter. The fix records Window/history/get and its safe return/exception completion without changing History behavior or getter shape. Local macOS arm64/Python 3.13 checks pass **94 focused** and **2552 passed, 2 skipped** full-suite tests. This is a new local fix beyond the combined release below; shared SDK and release artifacts are unchanged. Scope/evidence: `docs/history_entry_monitoring.md`.

**Previous release verified (`2026-11-15`): combined PRES-01/PRES-02/PRES-03 and WIN-MON-01.** Build source `40d1c1f5bd9c3a9d40f9ac9ba3e6930437dfddff` (tree `b7d518ecc9ab46a30812622041bd48f3c28ab1aa`) passes all 12 V8-linked release lanes, Python 3.11–3.14 on Linux x64, Windows x64 and macOS arm64. Each lane passes the combined **257-test focused gate**; full Linux/macOS are **2547 passed, 2 skipped**, Windows **2545 passed, 4 skipped**. Runs: Linux `43704599952`, Windows `43704600017`, macOS `43704687043`. Fixed V8 15.0.245.19 caches are reused; the host extension/wheels are rebuilt. Required V8 checks pass, macOS source pins/restore are verified, and branch protection is unchanged. **Latest shared SDK deployment remains BIND-01**; no environment installation or version-tag publication was performed. Source/run/artifact evidence and limits: `docs/bom_release_report.md`.

**Current queue (`2026-11-15`): BOM first.** Window/Location/Navigator/History
coverage and related BOM objects take precedence over further DOM nodes and the
proposed Web-data batch. This changes no runtime exposure. Counts and selected
candidate families: `docs/bom_coverage_plan.md`.

**Previous Window monitoring batch, release-verified in the combined build (`2026-11-15`): WIN-MON-01.** The
mapped PRES-03 Window names now enter structured native get/get_method and
supported set tracing. All 22 callable globals enter both watch_apis and
structured calls with safe argument/return summaries and synchronous exception
completion. Shell methods enter both channels, and shell/global plus namespace
accessors enter structured property tracing. Native data descriptors, stored
values and function identities remain unchanged. Local checks pass **550 focused**
and full macOS arm64/Python 3.13 **2547 passed, 2 skipped**; all **127 current
native shell methods** emit both channels in the sweep. Combined release verification is recorded above; BIND-01 remains the verified shared deployment. Boundary/report:
`docs/window_monitoring.md` / `docs/window_monitoring_report.md`.

**Previous local acceptance (`2026-11-15`): PRES-03.** The 49 missing
ordinary Window names have typed native-function/object/constant/flag exposure,
private canonical prototype shells, stable generation-owned identities,
prefixed rAF reuse and bounded window.event/reportError delivery. Backend
operations explicitly fail synchronously or by rejected Promise. The user
excludes the 821 missing global interface entries and authorizes native `open`
presence without window creation. Local checks pass **526 focused tests**, **28
profile/trace guards**, and full macOS arm64/Python 3.13 **2491 passed, 2 skipped**.
Ordinary names are **128/128**, handlers **125/125**. **Combined release verification is recorded above.**
The shared BIND-01 SDK and release/deployment status are unchanged. Boundary and
evidence: `docs/presence_03_window.md` / `docs/presence_03_report.md`.

**Previous local acceptance (`2026-11-15`): PRES-02.** Live native
DOMStringMap/NamedNodeMap/Attr interfaces, namespace-aware creation and attribute
operations, live namespace tag collections, Node root/normalize/position helpers
using the existing Node constants, same-context Document import/adopt, and inert text/html DOMParser
are implemented. Canonical wrappers, listeners, handlers, views and observer
records follow document ownership; generation teardown releases native handles.
Local acceptance: **489 focused passed, 1 xfailed**; full macOS arm64/Python 3.13:
**2454 passed, 2 skipped, 1 xfailed**. **Combined release verification is recorded above.** The shared SDK
is unchanged and BIND-01 remains release/deployment verified. Boundary:
`docs/presence_02_dom.md` / `docs/presence_02_report.md`.

**Previous local acceptance (`2026-11-15`): PRES-01.** Configured
Navigator identity/UAData, inactive UserActivation, empty ancestorOrigins,
UIEvent/Event additions, shared IDL handlers, Console additions and Screen
metadata are implemented for the approved offline slice. New interface members
use the unified native prototype registry, with per-generation ownership and
cleanup. Local acceptance passes **447 focused, 1 xfailed** and the full
macOS arm64/Python 3.13 suite **2417 passed, 2 skipped, 1 xfailed**; no complete release matrix
or shared SDK replacement has been performed for this batch. **Latest
release/deployment verified remains BIND-01 below.** Boundary:
`docs/presence_01_bom_events.md` / `docs/presence_01_report.md`.

**Latest shared deployment / previous release verified (`2026-11-15`): BIND-01.** Existing Reflect/Object wrappers and Performance/Crypto operations expose captured native names/arities without construction/own prototype; six Event-family constructors expose length one while retaining construction/inheritance. Original callbacks/lifetimes, History and named access remain intact. Source `f015745` passes 12 lanes with 87 focused tests; full suites are Linux/macOS **2371 passed, 2 skipped, 1 xfailed**, Windows **2369 passed, 4 skipped, 1 xfailed**. Shared SDK is backed up, upgraded and verified. Null-this, side-effecting key conversion and base Event without-new remain explicit behavior gaps; metadata parity is not full semantic transparency. Boundary/report: `docs/native_binding_restore.md` / `docs/native_binding_restore_report.md`.

**Previous release verified (`2026-11-15`): NAMED-01.** Source `374c81b` restores native WindowProperties active-document ID/name resolution and form control name/id access, inherited-member masking and bounded past names, alongside History. All 12 release lanes pass 56 focused tests; Linux/macOS full suites report **2340 passed, 2 skipped, 1 xfailed**, Windows **2338 passed, 4 skipped, 1 xfailed**. Duplicate matches use live collections; RadioNodeList remains a gap. No new Python export. Boundary/report: `docs/named_access_restore.md` / `docs/named_access_restore_report.md`.

**Caller-only configuration alignment (`2026-11-14`).** Portable `request_config` and installed `curl_profile` utilities unify actual HTTP/Page identity declarations and reject contradictory request overrides. They add no iv8 package exports or native/browser surface. Existing project callers are updated with backed-up user-file changes; local full suite reports **2314 passed, 2 skipped, 1 xfailed**, without claiming a new all-platform release. Boundary/evidence: `docs/request_configuration.md` / `docs/request_configuration_report.md`.

**Previous repository tooling addition (`2026-11-14`): offline scenarios and environment diagnostics.** Its tests are included in the NAMED-01 release above. CLI boundary/usage: `docs/offline_scenarios.md`; original local evidence: `docs/offline_scenarios_report.md`. It adds no distributed package export or network/clock behavior.

**JET-01 History native release verified; bounded live test still state -1 (`2026-11-14`).** Native source `dd67e49` passes all 12 platform lanes (**2120 passed, 2 skipped, 1 xfailed** each). After explicit user data-send approval, a same-session comparison with the unchanged original collector and identical JS test XHR adapter confirmed: old SDK fails at pushState with zero POSTs; the History SDK loads and emits two real POSTs, both HTTP201, but final `_abck` remains **-1**. The authorized two-POST budget is exhausted. This confirms the first execution blocker, with no server-pass or final root-cause claim. Stage 4 remains held. Evidence: `docs/jetstar_environment_repair.md`.

**Page split stage 3 verified (`2026-11-14`).** Source `2f02535` (tree `e0b9d47029c9ce78d37013d49ddcbd4368a7e817`) completes all seven host-object slices. `page_state.cpp` decreases from **8,774 to 2,852 lines**. Linux x64, Windows x64 and macOS arm64 passed all 12 Python 3.11–3.14 wheel/test lanes, each **2090 passed, 2 skipped, 1 xfailed**. The complete member-aware move audit matches **282 definitions, 0 differences**; **83 audit checks**, **29 object/prototype snapshots** and independent native compilation passed. Next is stage 4 monitoring extraction, outside this completed request. Evidence: `docs/page_state_split.md`.

**Page split stage 2 verified (`2026-11-14`).** Source `be5bdb4` (tree `cda6b32a807e3243a4ecb2b578e97d81eda92ded`) completes the pure C++ DOM data layer. `page_state.cpp` is **8,774 lines**. Linux x64, Windows x64 and macOS arm64 passed all 12 Python 3.11–3.14 wheel/test lanes, each **2090 passed, 2 skipped, 1 xfailed**. Seven pure translation units passed independent strict compilation; the move audit matched **317 definitions with 0 differences**, 20,000 DOM differential cases passed under UBSan, 56 audit checks passed, and 17 reflected object graphs matched. Stage 3 was authorized on `2026-11-14`. Evidence: `docs/page_state_split.md`.

**Page split stage 1 verified (`2026-11-14`).** Source `f5dbea5` (tree `f2cf965a2cc6037fb0933aeba03afe634f11e478`) completes all leaf-module slices. `page_state.cpp` is **10,065 lines**. Linux x64, Windows x64 and macOS arm64 passed all 12 Python 3.11–3.14 wheel/test lanes, each **2090 passed, 2 skipped, 1 xfailed**. Local syntax/link checks, 56 audit checks and 17 object-graph reflection comparisons passed; the move audit matched **403 definitions with 0 differences**. Stage 2 extracts the pure C++ DOM data layer. Evidence: `docs/page_state_split.md`.

**Page source split preparation verified (`2026-11-14`).** Stage 0 source `973ac99` (tree `6751ff9c9f419d9b67054677744eef8a3d4f4646`) passed 56 audit checks and all 12 native wheel/test lanes, each **2090 passed, 2 skipped, 1 xfailed**. Linux and Windows used hosted release CI. macOS arm64 used a local four-version release matrix after hosted runners reported capacity exhaustion. The complete stage 1 verification is recorded above. Evidence and artifacts are in `docs/page_state_split.md`. M11-53 remains the next numbered feature.

**Latest verified open exposure regression repair (`2026-11-07`).** The default
Window open stub is withdrawn. The other Web IDL corrections remain available.
Source `f882344` (tree `c4ba8bee511316e69d1f8f58e865c036a6cec56c`)
passed Linux `42350637889`, Windows `42350641803` and macOS arm64
`42350648456` (macos-15), Python 3.11–3.14 each **2050 passed, 2 skipped,
1 xfailed**. The immutable Chrome probe has 74 matches and one declared
unavailable-open profile gap. macOS focused checks each passed 172 tests with
that one expected failure. Installed cp311 acceptance returned NMPA document
200 and data business code 200 with 10 rows. The original Customs caller
returned 200 in three independent runs after adding its missing second-hop
Referer. A fourth run confirmed the business title. Scope, causal evidence and release records are in
`docs/native_binding_regression.md`.

**Previous verified Web IDL environment repair (`2026-11-07`).** ENV-01 through
ENV-06 now cover native method metadata, receiver brands, shared interface
inheritance and defining-prototype descriptors. Native standalone object state,
document-root mutation notifications and explicit offline capability behavior
are included. Source `f42acae` (tree
`3d2d9351d45815e85f53f0f91fa4ad805fff49f8`) passed Linux `42326713519`,
Windows `42326717311` and macOS arm64 `42326726715` (macos-15), Python
3.11–3.14 each **2050 passed, 2 skipped** (2,052 collected). macOS focused
checks each **189 passed**. V8 CI `42326682563` / `42326787518` passed.
The installed cp311 wheel matched the user's original capture **75/75** and
the previous browser report **27/27**. Boundary, artifact IDs, helper restoration
and deployment evidence are in `docs/webidl_environment_semantics.md` and
`docs/webidl_environment_report.md`. M11-53 remains the next numbered feature.

**Previous verified browser compatibility repair (`2026-11-06`):** reflected
meta/script/anchor properties, stable node wrappers, live tag/class collections,
IDL accessors/brands, trailing-body recovery, document tree edits, document.all,
bounded capability behavior, offline navigation intents and opt-in async errors.
Source `15edd82` (tree `905d1f671bc31fd25b2aee78c13258a6318ec36a`) passed
Linux `42064333308`, Windows `42064342679`, and macOS arm64 `42064322136`
(macos-14), Python 3.11–3.14 each **1931 passed, 2 skipped** (1,933 collected).
V8 CI `42064100130` passed; macOS focused runs each **53 passed**. The original
independent report probe passed **27/27** against the installed final wheel.
Contract, artifact IDs, source/driver restoration and remaining limits:
`docs/browser_compatibility_repair.md`. M11-53 focus/visibility remains the next
numbered feature milestone; actual navigation and networking remain absent.

Last reviewed: `2026-11-15` · Latest verified numbered milestone: **M11-52**
(Window messaging — `postMessage` / `MessageEvent`), verified on real V8 (Linux +
Windows + macOS arm64). It follows **M11-51** (Window event handler attributes),
**M11-50** (Window scroll/focus/UI completion), **M11-49** (HTML string APIs),
and **M11-48** (Node foundation — Text/Comment/
DocumentFragment nodes, live `textContent`, active `characterData` records),
**M11-47** (Document identity), **M11-46** (`document.cookie`), and
**M11-41..M11-45** (BOM viewport/media/device metadata). The post-M11 host
access
trace steps 1–4 plus the step-5 BOM-callback, window metadata, nested metadata,
static visualViewport, navigator-storage-manager, navigator-permissions,
matchMedia-result, legacy-navigator, and window-alias groups, plus step-6a
value/argument/return summaries, step-6b method-reference reads, step-6c
delete/enumeration/define operations, step-6d explicit has/descriptor queries,
step-6f Reflect target metadata, step-6g native callback/getter summaries, and
step-6h synchronous exception metadata, plus the step-7 aggregated
`Page.access_trace_report()` workflow, are also verified (Linux + Windows +
macOS arm64, `2026-11-02`); see `docs/host_access_trace.md` and
`docs/host_access_trace_workflow.md`.

## 0. What this document is

Readable monitoring addition, verified (`2026-11-04`):
`Page.read_access_trace(clear=True, *, format="raw")` keeps the default event
dict and accepts `format="text"` for a concise string log. No JS/native capture
changes. Source `1599fd5` passed Linux `41848358166`, Windows `41848373389`, and
macOS arm64 fallback `41850244647`, Python 3.11–3.14 each `1878 passed, 2 skipped`;
macOS focused checks each `79 passed`. Contract/artifacts/restoration are in
`docs/access_trace_text.md`.

Sixth internal extraction, verified (`2026-11-04`): bounded HTML
entity decoding and escaping now live in `html_entities`. DOM parsing/ownership,
raw/RCDATA decisions, serializer traversal, and the public surface are unchanged.
Source `85b2d20` passed Linux `41828654174`, Windows `41828670556`, and macOS
arm64 `41828851448`, Python 3.11–3.14 each `1822 passed, 2 skipped`; focused
macOS runs each `63 passed`. See `docs/page_html_entities_refactor.md` for
source trees, artifacts, and independent evidence.

Fifth internal extraction, verified (`2026-11-04`): Base64 byte
encoding/forgiving decoding is independent of V8 in `base64.h` / `base64.cpp`.
Host conversion, validation, exceptions, and the M8-4 surface are unchanged.
Source `10151d4` passed Linux `41797209223`, Windows `41797219218`, and macOS
arm64 `41797389405`, Python 3.11–3.14 each `1816 passed, 2 skipped`; focused
macOS runs each `32 passed`. See `docs/page_base64_refactor.md` for artifacts
and independent verification.

Fourth internal extraction, verified (`2026-11-04`): byte-level
query parsing/serialization now lives in `query_parameters`. URLSearchParams
still owns canonical text in a GC-managed private slot; JS semantics and
snapshot behavior are unchanged. Source `f017a01` passed Linux `41791203775`,
Windows `41791210361`, and macOS arm64 `41791328195`, Python 3.11–3.14 each
`1806 passed, 2 skipped`; focused macOS runs each `54 passed`. See
`docs/page_query_refactor.md` for source trees, artifacts, and evidence.

Third internal extraction, verified (`2026-11-04`): shared minimal
URL decomposition/resolution now lives in `url_parser.h` / `url_parser.cpp`.
There is no public-surface or normalization change; host-layer URL consumers
keep their existing semantics. Source `2e30d48` passed Linux `41783823684`,
Windows `41783830832`, and macOS arm64 `41783905526`, Python 3.11–3.14 each
`1799 passed, 2 skipped`; macOS focused URL/consumer runs each `76 passed`.
See `docs/page_url_refactor.md` for source trees and artifacts.

Second internal extraction, verified (`2026-11-04`): Cookie parsing,
fixed-epoch expiry, serialization, and storage are in `CookieJar`, owned by
`PageState`. The M11-46 public surface and DocumentHost trace/coercion path are
unchanged. Source `347dfbf` passed Linux `41764895229`, Windows `41764904132`,
and macOS arm64 `41764990337`, Python 3.11–3.14 each `1793 passed, 2 skipped`;
macOS focused Cookie tests each `11 passed`. See `docs/page_cookie_refactor.md`
for source trees, artifacts, and verification details.

Internal maintenance after M11-52 extracts selector parsing into
`selector_parser.h` / `selector_parser.cpp` and adds PR/push V8 CI. Verified on
`2026-11-04`: source `917cbfb`, Linux `41759793220`, Windows `41759812090`,
macOS arm64 `41760140836`, Python 3.11–3.14 each `1787 passed, 2 skipped`.
No public surface changes. See `docs/page_refactor.md` for full evidence and
the real-V8 merge policy. M11-53 remains the next feature milestone.

This is the **single overview page** for the runtime as it actually exists at `HEAD`.
It exists because the repository's oldest formal contract — `docs/api_contract.md` —
covers **only** the M1 `JSContext` kernel, which is a small fraction of the current
surface. Reading that file alone leads to the wrong conclusion that this project
exposes M1 behavior only.

Precedence when documents disagree:

1. the code (`python/iv8/`, `src/core/page_state.cpp`, `src/core/browser/`) and the test suite;
2. the milestone summary for the feature in question (§5 below);
3. this index;
4. `docs/api_contract.md` — authoritative for `JSContext` **only**.

This index is a **map, not a contract**. It does not freeze behavior; the milestone
summaries in §5 do that. When a new milestone lands, update §1/§2/§5 and the header
above.

## 1. Layer model

```text
M1 core                     JSContext — isolate/context ownership, eval, conversion,
                            structured errors, disposal, threading

first-layer hosted runtime  Page — host objects, browser-like globals, minimal DOM,
(M2–M8)                     scripts + lifecycle, forms, web-platform globals

second-layer monitoring     Page DevTools/Inspector attach base + opt-in watch
(M9–M10)                    channels
```

The layers stay separated on purpose: process-wide V8 ownership, per-context isolate
ownership, the `Page` hosted runtime, and the monitoring surface are distinct
concerns. See `docs/architecture.md` §4 (M1 core) and `docs/decision_log.md` §5.

## 2. Public Python surface

Everything exported from `iv8`:

```python
from iv8 import (
    JSContext, JSValue, JSUndefined, Page,
    JSError, JSConversionError, JSContextBusyError, JSContextDisposedError,
    __version__,
)
```

Module-level state (no `init` / `shutdown` API): `__version__`, `_v8_version`,
`_v8_commit`, `_v8_linked`, `_v8_runtime_version`.

### 2.1 `JSContext` — M1 kernel

`eval(source, *, to_py=False, name="<eval>")`, `dispose()`, `disposed`, `version`,
context-manager use. Frozen in `docs/api_contract.md`; unchanged by every later
milestone.

### 2.2 `Page` — first-layer runtime

| Member | Milestone | Notes |
|---|---|---|
| `eval(source, *, to_py=False, name="<eval>")` | M2-1 | same semantics as `JSContext.eval` |
| `dispose()` / `disposed` / `__enter__` / `__exit__` | M2-1 | delegates to the owned context |
| `run_timers()` | M2-4 | manual pump; timers never run in the background |
| `run_jobs()` | M2-4, M11-4, M11-5, M11-8 | drains the microtask queue (`Promise` reactions + `queueMicrotask` + MutationObserver + FileReader deliveries) |
| `run_animation_frame()` | M11-2 | manual pump; runs one frame of `requestAnimationFrame` callbacks |
| `run_idle_callbacks()` | M11-3 | manual pump; runs one round of `requestIdleCallback` callbacks |
| `tick()` | M11-29, M11-30 | one virtual-time turn: microtasks, then the earliest due timer, due frame, or one idle round |
| `advance(ms, max_steps=10000)` | M11-29, M11-30 | bounded virtual-time window over timers, frames, idle, and microtasks |
| `run_until_idle(max_steps=1000)` | M11-29, M11-30 | auto-advance through timers/frames/idle until all queues are empty |
| `event_loop_time_ms` | M11-29, M11-30 | read-only per-generation virtual clock advanced by timer/frame due times; reset by `load()` |
| `load(html, base_url, scripts=None, resources=None)` | M2-5, M3-1, M3-5; constructor monitoring mode | static load model; preserves the Page's constructor logging mode. A `mode` argument is rejected before loading; see `docs/page_monitoring_modes.md` |
| `ready_state` | M3-2 | Python lifecycle (`"loading"` / `"complete"`), distinct from JS `document.readyState` |
| `Page(environment=None, *, mode="prod")` | M11-1, M11-17, M11-24..M11-27, M11-35, PRES-01; constructor monitoring mode | optional read-only host-environment baseline; accepts the flat 39-key form or nested `navigator` / `screen` / `window` sections. Keyword-only `debug`/`prod` logging mode is fixed at construction; default `prod` is quiet. |
| `get_default_environment()` | M11-1 | static; returns a fresh flat `dict` copy of the default template |
| `get_defaults()` | M11-17 | static; returns a fresh nested `{navigator, screen, window}` dict |
| `read_navigation_requests(clear=True)` | browser compatibility repair, verified 2026-11-06 | bounded offline assign/replace/reload intents; requests/dropped_requests/max_requests; never loads a document |
| `capture_async_errors(enabled=True)` / `read_async_errors(clear=True)` | browser compatibility repair, verified 2026-11-06 | opt-in bounded timer/job/Promise/frame/idle/listener diagnostics; errors/dropped_errors/max_errors; scheduling is unchanged |

`resources` (M3-5) was the only new Python parameter M3–M8 added; `environment`
(M11-1) is the next one. `Page` has no `document` / DOM / event API on the Python
side — the DOM is JS-side only.

The local PRES-01 environment accepts 39 flat keys (release BIND-01 has 36).
Navigator: `userAgent` / `appVersion` / `platform` /
`language` / `appName` / `appCodeName` / `product` / `vendor` / `vendorSub` /
`productSub` / `doNotTrack` / `connectionEffectiveType` (`str`),
`webdriver` / `onLine` / `cookieEnabled` / `pdfViewerEnabled` /
`connectionSaveData` (`bool`), `languages` (non-empty `list[str]`), and
`hardwareConcurrency` / `maxTouchPoints` / `connectionRtt` (`int`),
`connectionDownlink` (`int` or `float`, stored `float`). PRES-01 adds
`deviceMemory` (finite positive `int` or `float`, default 8) and a closed
`userAgentData` mapping. Omitted `appVersion` derives from configured userAgent;
omitted UAData metadata derives from configured userAgent/platform or explicit
empty defaults. Brand records are copied; no host-device query occurs.
Screen and window:
`screenWidth` / `screenHeight` / `availWidth` / `availHeight` /
`screenAvailLeft` / `screenAvailTop` / `screenColorDepth` / `screenPixelDepth` /
`innerWidth` / `innerHeight` / `outerWidth` / `outerHeight` / `screenX` /
`screenY` (`int`) and `devicePixelRatio` (`int` or `float`, stored `float`).
Omitted keys inherit the defaults, and the original values are unchanged.
Validation is strict and runs in the Python facade before any native page exists
(unknown key or wrong type → `TypeError`, nothing partially installed). Values
are re-applied to every `load()` generation. M11-17 additionally accepts the
nested form `{"navigator": {...}, "screen": {...}, "window": {...}}` (flattened
to the same keys; mixing nested and flat keys is rejected) and adds
`Page.get_defaults()` for the nested shape. See
`docs/m11_1_host_environment.md`, `docs/m11_12_17_dom_web_batch.md`,
`docs/m11_24_28_host_environment_batch.md`, and
`docs/m11_35_bom_metadata.md`.

### 2.3 `Page` — second-layer monitoring

API-access logs are controlled only by the constructor mode. The former manual
start/stop/read/report family is removed; its historical rows below remain
fixed-source evidence only. Independent Inspector/watch methods retain their
contracts. All controls are Python-side, with no new JS-visible global.

| Member | Milestone | Watches |
|---|---|---|
| `devtools_url()` | M9-1 | starts the per-`Page` CDP discovery + WS endpoint bridged to V8 Inspector |
| `watch_apis(paths, break_on_hit=False)` / `read_watch_api_hits()` | M9-2, M9-3 | host-method calls by dotted `"receiver.method"` path |
| `watch_reflect_get(enabled=True, break_on_hit=False)` / `read_reflect_get_hits()` | M9-4 | `Reflect.get` |
| `watch_reflect_has(...)` / `read_reflect_has_hits()` | M9-5 | `Reflect.has` |
| `watch_reflect_ownkeys(...)` / `read_reflect_ownkeys_hits()` | M10-1 | `Reflect.ownKeys` |
| `watch_object_keys(...)` / `read_object_keys_hits()` | M10-2 | `Object.keys` |
| `Page(mode="debug" / "prod")` | Constructor-only logging (`2026-11-28`) | Debug emits API activity and iv8 values after load/eval/pumps, including before first load and failed scripts. Absent property reads print `undefined`; known method references print `<Function>`; calls show captured results or actual exceptions. Mode persists across reloads; prod is quiet. Known native hosts retain concrete types without JS inspection. No load mode, public manual trace/read/aggregation API or added missing-API diagnosis; see `docs/page_constructor_mode.md` and `docs/mode_output_values.md`. |

Shared semantics across the five watch channels:

- each `read_*` is **read-and-clear** and returns `list[dict]`; the five logs are
  independent and never cross-talk;
- a hit carries `resource_name` (the executing script's name, or `""`) and `type`;
  `watch_apis` hits also carry `path`, and the `Reflect.get`/`Reflect.has` hits carry
  `property`. `Reflect.ownKeys` / `Object.keys` take no key, so their hits have **no**
  `property` field. The three Reflect channels also carry `target_type` /
  `target_label`; unrecognized targets are `"unknown"` with an empty label;
- the wrapper records and then delegates to the real method — observable behavior is
  unchanged;
- `break_on_hit=True` pauses the Inspector **only when a DevTools session is
  attached**; with none attached it records only — no pause, no error;
- configuration is `Page`-level and **persists across `load()`**; the hooks are
  re-installed per generation. Never enabling any of it leaves runtime paths at zero
  overhead.

The **host access trace** is a separate, later channel, not part of the five
watch channels above: it is default-off, has no `break_on_hit`, records user-origin
generic `HostObject` getter/setter/method entries (subject to an
optional object-type filter), records `get_probe`/`resolution: "missing"` for
absent HostObject string keys, records performance/crypto/Storage native callback
calls plus Storage `length` reads, records the traced window metadata accessors
(`innerWidth` / geometry / flags / `window.name`), nested
connection/orientation/timeOrigin reads, static visualViewport
metadata/handler/method accesses, navigator.storage parent reads plus manager
method calls, navigator.permissions query calls plus PermissionStatus name/state/method
accesses, matchMedia result calls/gets/method calls, legacy navigator metadata,
window parent/top/frames/opener get/set events, generic/native get/set/call
and query completion metadata (returned/threw outcome plus primitive
value/argument/return summaries and synchronous exception
name/message/location/stack), `get_method` references (adjacent calls fold into
`call`), step-6c `delete`/`own_keys`/`define_property` request events
(enumeration events have an empty member; results and descriptors are
unchanged), and step-6d / `MON-A1` existence, structural, and definition queries: instance `'prop' in target` (`has`) across `HostObject` wrappers, `PluginArray`/`MimeTypeArray`/`Plugin`, `NamedNodeMap`/`DOMStringMap`, `HTMLCollection`/`HTMLAllCollection`, `Storage`, and `CSSStyleDeclaration`; plus debug-only eager wrappers (`Reflect.has`, `Object.hasOwn`, `Object.prototype.hasOwnProperty`, `Object.getOwnPropertyDescriptor`, `Reflect.getOwnPropertyDescriptor`, `Object.getOwnPropertyDescriptors`, `Object.keys`, `Object.getOwnPropertyNames`, `Object.getOwnPropertySymbols`, `Reflect.ownKeys`, `Object.defineProperty`, `Reflect.defineProperty`, `Reflect.deleteProperty`) resolving `HostObject` wrappers, `window`, WebIDL `Interface.prototype`s and constructors, `Storage`, live DOM collections, and registered native API value objects (`Page()` / `Page(mode="prod")` leaves V8 builtins unwrapped; see `docs/mon_a1_existence_and_structural_queries.md`), and `MON-A2` debug-only secondary field/index/missing-property tracing on host-returned BOM/Performance/DOM arrays and dictionaries (`navigator.languages`, `NavigatorUAData` `brands`/`toJSON()`/`getHighEntropyValues()`, `StorageEstimate`/`StorageUsageDetails`, `Performance*JSON`/`PerformanceEntryList`, `PerformanceObserver` `supportedEntryTypes`/`takeRecords()`/`entryList.getEntries*()`/callback options, `navigator.getGamepads()`/`getInstalledRelatedApps()`, `MediaDevices`/`MediaCapabilities`/`MediaKeySystemConfiguration`/`DOMRectJSON`, `LockManagerSnapshot`/`LockInfo`, `ValidityState`, and DOM snapshot `NodeList` arrays; `Page()` / `Page(mode="prod")` returns raw unproxied V8 arrays/objects; see `docs/mon_a2_returned_structure_tracing.md`). It returns events plus a coverage report. The implemented
WIN-MON-01 extension adds the 49 mapped PRES-03 global reads/supported writes,
22 callable globals and declared shell method/accessor paths, with local
acceptance passed and combined release verified above. watch_apis observes calls only. Native data
descriptor queries can also evaluate their getter and record get without
changing descriptor kind/value/flags (`Object.getOwnPropertyDescriptors` suppresses bulk internal data-getter noise under a single `member="*"` descriptor event). Read-only writes and construction attempts
that V8 rejects before native entry do not create invented native events.
Replacing a mapped data property with a user JS accessor
ends that native data path. See `docs/window_monitoring.md`.

[MON-A5](mon_a5_access_locations.md) adds a leading `[script:line:column]` to
debug operation lines. Lines and UTF-16 columns start at one. A missing or
unnamed location displays `[unknown]`. Confirmed misses, write attempts and
failures can display up to five user frames. Display folding applies to the
same user chain within one batch. Promise results retain the issuing site.
The existing execution resource name and raw exception fields keep their
original meanings. Full asynchronous parent chains and source-map resolution
are outside this slice.

[MON-A4](mon_a4_async_monitoring.md) records a host Promise's initial state
and links the terminal result to its original call or getter. The debug drain
also reports callback failures and rejections without a handler at that
boundary. Pending observations are weak between drains. The opt-in
`capture_async_errors()` buffer and explicit job pumps stay independent.

[MON-A3](mon_a3_protocols_and_attempts.md) observes native iterator and async
iterator reads, missing symbol probes, rejected independent callbacks and
read-only writes. Native symbol keys carry `member_kind="symbol"`. Intercepted
read-only assignments use `set_attempt` and preserve the engine's assignment
semantics. The two live collection interfaces now enforce their own receiver
brands and expose Chrome-derived native method and getter signatures.

Tracing still does not cover MediaQueryList/PermissionStatus
`onchange`/missing probes,
unmapped global binding reads, arbitrary user-created plain JS objects,
symbol reads on uninstrumented plain prototypes and unknown Proxy chains,
raw `'prop' in window` or `'prop' in Interface.prototype`
(V8 15.0 `NamedPropertyQueryCallback` lacks receiver/operation context),
direct writes on plain targets without native setter interception,
exact settlement timing, arbitrary handled user Promise chains, callback paths without error hooks or missing probes on
non-HostObject prototypes in this slice. See `docs/host_access_trace.md`,
`docs/mon_a1_existence_and_structural_queries.md`, and
`docs/mon_a2_returned_structure_tracing.md`.

Not public surface: `_core.Page.devtools_pause_count()` is an internal test probe for
pause evidence (M9-3).

## 3. JS-side surface (reachable only through `Page.eval`)

Installed per generation by `install_page`:

- **PRES-03 Window ordinary-member presence (implemented; locally accepted; combined release verified above)** —
  the fixed 49-name ordinary inventory is exposed with captured JavaScript types
  and native function names/arities/source/constructability. GPU usage namespaces,
  NodeFilter constants, CSS and related BOM object shells use per-generation
  canonical private prototypes and stable identities; this does not bulk expose
  the separate 821 missing global interface entries or implement their
  backends. Namespace methods are typed entry points with explicit unsupported
  execution where the subsystem is absent.
  `webkitRequestAnimationFrame` / `webkitCancelAnimationFrame` reuse the existing
  callback scheduler. `window.event` tracks the current synthetic callback,
  restores prior state after nested delivery and supports the bounded replaceable
  property model. `reportError` delivers error/message through the existing
  synthetic event path; the earlier single-Event/false-cancellation onerror model
  is retained. Chrome's five-argument legacy semantics remain a profile gap.
  `open`, `getComputedStyle`, `getSelection`, `find`, `fetchLater`, and
  legacy filesystem operations throw NotSupportedError (PRES-03's initial
  `when` NotSupportedError stub is superseded by BOM-08's inherited
  `EventTarget.prototype.when`). Image/device/font/picker
  operations return explicitly rejected Promises. `close`, capture/releaseEvents
  and requestResize are bounded no-ops; deterministic flags/constants report
  only this offline profile. User-authorized native `open` exposure supersedes
  the old absence expectation for this candidate only; window creation, layout,
  networking, device access and persistent storage are not implemented by these
  names. See `docs/presence_03_window.md` for the exact 49-name boundary.

- **PRES-02 DOM logic/reflection (locally accepted; combined release verified above)** —
  stable `HTMLElement.dataset` uses DOMStringMap; stable `Element.attributes`
  uses a live NamedNodeMap with Attr identities. `Attr.prototype` inherits
  `Node.prototype`; names, values, namespace information and owner references
  reflect the same backing state as the existing attribute APIs. NamedNodeMap
  supports indexed/item and named lookup, set/remove and their namespace forms;
  attribute writes feed the existing observer channels.
  `createElementNS` / `createAttribute` / `createAttributeNS`, attribute-node
  operations, `getAttributeNS` / `setAttributeNS` / `hasAttributeNS` /
  `removeAttributeNS`, and live `getElementsByTagNameNS` use namespace/localName/
  prefix metadata with the correct Element/HTMLElement/Attr interface kind.
  Namespace metadata does not supply SVG rendering or a full SVG interface set.
  Node supplies constants, `getRootNode` (without Shadow DOM), `normalize` and
  `compareDocumentPosition`. Normalization preserves the first non-empty Text
  identity and delivers characterData/childList records in mutation order.
  `Document.importNode` clones into its receiver; `adoptNode` detaches and moves
  within the same Page context while retaining wrappers, listeners, handlers,
  live attribute/collection views and canonical observer-record targets.
  Document-node inputs and cross-Page/isolate moves remain unsupported.
  `new DOMParser().parseFromString(source, "text/html")` returns an independent
  inert HTMLDocument using the bounded parser and html/head/body recovery;
  scripts and resources do not execute/load. Other valid XML MIME types throw
  NotSupportedError, invalid MIME types throw TypeError. XMLSerializer and full
  XML/HTML5 parsing remain outside this batch. See `docs/presence_02_dom.md`.

- **BOM-04..BOM-08 Navigator completion and Observable/`EventTarget.prototype.when` (local Mac and hosted Linux/Windows validated)** —
  `BOM-04` adds the ten secure `Navigator.prototype` methods (`canShare`, `share`,
  `setAppBadge`, `clearAppBadge`, `registerProtocolHandler`,
  `unregisterProtocolHandler`, `getUserMedia`, `webkitGetUserMedia`,
  `requestMIDIAccess`, `requestMediaKeySystemAccess`), constructible
  `DOMException`, ClearKey EME, and `File` branding (`docs/bom_04_navigator_methods.md`).
  `BOM-05` adds `geolocation`, `mediaSession`, `mediaCapabilities`, and secure
  `clipboard`, `credentials`, `locks`, `wakeLock`, `keyboard` plus 17 interfaces
  (`docs/bom_05_permission_objects.md`). `BOM-06` adds secure `bluetooth`, `hid`,
  `serial`, `usb`, `xr`, `gpu`, `presentation` plus 10 interfaces
  (`docs/bom_06_device_objects.md`). `BOM-07` adds `ink`, `windowControlsOverlay`,
  and secure `cpuPerformance`, `devicePosture`, `login`, `managed`,
  `mediaDevices`, `serviceWorker`, `storageBuckets`, `virtualKeyboard` plus 17
  interfaces including constructible `DOMRectReadOnly` and `DOMRect`, reaching
  **70/70** secure `Navigator` (`docs/bom_07_remaining_navigator.md`). `BOM-08`
  adds native `Observable`, `Subscriber`, `AbortController`, `AbortSignal`, and
  `EventTarget.prototype.when`, bringing `navigator.connection` (**9/9**),
  `screen.orientation` (**9/9**), and `visualViewport` (**14/14**) to 100% and
  restoring inherited `window.when === EventTarget.prototype.when`
  (`docs/bom_08_observable_when.md`, `docs/bom_08_release_report.md`).

- **BOM-03 legacy quota (local Mac and hosted Linux/Windows validated)** — native shared
  webkitTemporaryStorage/webkitPersistentStorage getters, private
  DeprecatedStorageQuota methods, deterministic quota values and task/synchronous
  opaque error delivery. The required native DOMError constructor and accessors
  are included. This supersedes the old bootstrap quota shape/job/failure profile.
  See `docs/bom_03_legacy_quota.md` / `docs/bom_03_legacy_quota_report.md`.

- **BOM-02 Navigator continuation (local Mac and hosted Linux/Windows validated)** —
  native getInstalledRelatedApps in the existing secure-context profile,
  fresh empty related-app results delivered as a private Page task; native
  vibrate conversion with the no-trusted-activation result. API shape and
  observable conversion follow Chrome 157.0.8103.80. See
  `docs/bom_02_navigator.md` / `docs/bom_02_navigator_report.md`.

- **BOM-01 offline capabilities and event foundations** — native
  `navigator.getGamepads()` returns a fresh eight-null-slot array matching the
  captured no-device Chrome profile. Stable `navigator.scheduling` exposes native
  `Scheduling.isInputPending(options)` with dictionary conversion and false
  results without trusted input. NetworkInformation, ScreenOrientation and
  VisualViewport have shared native interfaces and synthetic EventTarget support;
  onscrollend and orientation lock/unlock complete the selected name slice
  (the three Observable-dependent `when` methods are subsequently completed by
  `BOM-08`). See
  `docs/bom_01_capabilities.md` / `docs/bom_01_capabilities_report.md`.

- **PRES-01 BOM/event additions (previous local acceptance; combined release verified)** —
  Navigator `appVersion` / `deviceMemory` / `userAgentData` / `userActivation`;
  UAData values come from caller configuration or declared-UA derivation, with
  empty defaults for unconfigured high-entropy hints. `NavigatorUAData`,
  `UserActivation` and `DOMStringList` are native HostObjects with shared
  defining prototypes and illegal public constructors. UAData `brands` are
  fresh frozen arrays; `getHighEntropyValues` and `toJSON` are prototype
  methods. UserActivation stays false/false without trusted input, and
  `location.ancestorOrigins` is a stable empty list in the single-context model.
  Event adds phase constants, `composed` / virtual `timeStamp` / `isTrusted` /
  `srcElement`, `cancelBubble` / `returnValue`, `initEvent` and `composedPath`.
  Native inheritance is Event → UIEvent → MouseEvent/KeyboardEvent/FocusEvent;
  the registry holds the actual constructor/prototype pairs, preventing a
  second hierarchy on later lookup. Shared Event members belong to prototypes,
  with the reference's own `isTrusted` accessor retained on instances.
  IDL handlers use shared native storage: Window keeps its own accessors, while
  Document/HTML elements use the reference-derived defining prototypes. Console
  keeps its own namespace methods; Screen additions follow the same approved
  boundary. Cached objects and handler state reset by
  generation, V8 handles release before isolate disposal, and transient event
  path/dispatch state clears after delivery. No trusted input, real device
  probing, rendering, permissions or networking is added. See
  `docs/presence_01_bom_events.md` for the complete name sets and limitations.

- **JET-01 bounded History (native release verified; live target state not reached)** — native
  History object/prototype and methods; cloned state, same-document same-origin
  HTTP(S) push/replace, length and scrollRestoration. Location and Document URL
  reflect successful commits. Back/forward/go record offline traversal/reload
  intents without execution. History resets per load; popstate/hashchange
  traversal, opaque/file URL rewriting and full DOMException branding remain
  profile gaps. See `docs/jetstar_environment_repair.md`.

- **browser compatibility repair** (verified 2026-11-06) — reflected meta/script
  inputs, anchor/area URL components, shared IDL accessors with receiver checks,
  stable node identity, bounded trailing-body normalization, live query collections,
  document.all, inline CSSStyleDeclaration, unavailable Canvas contexts, and offline
  navigation/error diagnostics. Exact overrides to historical milestone contracts
  and remaining limitations: `docs/browser_compatibility_repair.md`;
- **global roots** — `window` / `globalThis` / `self` (all the same object);
- `console` (`log` / `info` / `warn` / `error` plus M11-28 `debug` / `trace` /
  `table` / `dir` / `group` / `groupEnd` / `time` / `timeEnd` / `assert` /
  `count` → Python `logging`, logger `iv8.console`). PRES-01 adds `clear` /
  `countReset` / `dirxml` / `groupCollapsed` / `profile` / `profileEnd` /
  `timeLog` / `timeStamp`; `timeLog` uses the explicit Page clock, while UI
  clearing and profiling remain no-ops without those backends. BOM-09 completes
  `console` (`25/25`) in Chrome 158's own-key order and method arities (`0`
  except `context(name)` with `length=1`), adding `context(name)` (22 contextual
  methods), `createTask(name)` (`task.run(fn)`), the `memory` accessor (fresh
  private `MemoryInfo` objects), and `Symbol.toStringTag = "console"`;
- `navigator` (`userAgent` / `platform` / `language` / `webdriver` plus M11-24
  `languages` / `onLine` / `cookieEnabled` / `hardwareConcurrency`, M11-27
  `appName` / `appCodeName` / `product` / `vendor` / `vendorSub` /
  `productSub`, and M11-35 `maxTouchPoints` / `pdfViewerEnabled` / `doNotTrack` /
  `connection`) and `location` (`href` / `origin` / `protocol` / `host` /
  `hostname` / `port` / `pathname` / `search` / `hash` / `toString()`) — metadata remains read-only;
  `navigator.connection` is a stable native NetworkInformation with configured
  `effectiveType` / `rtt` / `downlink` / `saveData`, onchange and synthetic
  EventTarget dispatch under BOM-01; `location` still derives from the base URL
  with assign/replace/reload recording offline intents. The compatibility repair
  also adds prototype webdriver, sendBeacon refusal, a secure-context deterministic
  getBattery Promise and bounded webkitPersistentStorage callbacks; see its contract;
- `screen` (`width` / `height` / `availWidth` / `availHeight` plus M11-25
  `colorDepth` / `pixelDepth` and M11-35 `availLeft` / `availTop` / `orientation`)
  and the `window` dimensions `devicePixelRatio` / `innerWidth` / `innerHeight`
  plus M11-26 `outerWidth` / `outerHeight` / `screenX` / `screenY` — read-only,
  configured via `Page(environment=...)`; M11-35 adds mutable `window.name`,
  read-only `window.length` (0), `screenLeft` / `screenTop`, and
  `isSecureContext` derived from the base URL. `screen.orientation` is a
  stable native ScreenOrientation with read-only `type` / `angle` derived from
  width/height, onchange and synthetic EventTarget dispatch. BOM-01 adds
  `lock` (validated rejected Promise; no device backend) and no-op `unlock`;
  these dimensions feed no layout engine (see the M11-50 scroll stubs below).
  M11-39 adds
  the single-context browsing metadata: replaceable `window.parent` / `frames`,
  unforgeable read-only `window.top`, and writable `window.opener` (initially
  `null`), with no child frames or popups (same-window `postMessage` arrives in
  M11-52 below);
- **visual viewport + window flags** (M11-41) — read-only
  `visualViewport` (`width` / `height` from `innerWidth` / `innerHeight`,
  zero offsets, `scale=1`). BOM-01 supplies a native VisualViewport prototype,
  EventTarget listeners/synthetic dispatch and onresize/onscroll/onscrollend
  handler slots. No device-generated scroll/zoom/resize events or layout changes
  are introduced; see `docs/bom_01_capabilities.md`. Read-only `window.origin`,
  `crossOriginIsolated` (`false`), and `closed` (`false`); configurable native
  accessor `frameElement` (`null`, repaired 2026-12-06; see
  `docs/frame_element_descriptor.md`). The window `parent`/`top`/`frames`/`opener` aliases are traced
  accessors under step 5i with unchanged replaceable/read-only behavior;
- **window scroll / focus / UI completion** (M11-50) — read-only, access-traced
  `scrollX` / `scrollY` (always `0`) and `pageXOffset` / `pageYOffset`
  aliases; no-op `scroll` / `scrollTo` / `scrollBy`, `focus` / `blur` (with
  `document.hasFocus()` still `false`), `moveBy` / `moveTo` / `resizeBy` /
  `resizeTo`, and `stop`; writable `status` (ToString, reset per `load()`);
  read-only BarProp metadata (`locationbar` / `menubar` / `personalbar` /
  `scrollbars` / `statusbar` / `toolbar`, each `{visible: true}`); and a
  read-only `clientInformation` alias of `navigator`. All ten methods are
  watchable through `watch_apis`. No layout, scroll events, focus machinery,
  navigation, or OS window management;
- **window messaging** (M11-52) — `window.postMessage(message, targetOrigin?,
  transfer?)` for the single window. The message is structured-cloned at send
  time; target origins are bounded to `*` / `/` / the page origin (other values
  drop); delivery is an asynchronous FIFO timer task observed by
  `Page.run_timers()` or a facade turn, not `run_jobs()`. `MessageEvent`
  extends `Event` with `data` / `origin` / `lastEventId` / `source` / `ports`;
  `source` is the same window and `ports` is empty. No iframes, workers,
  transferables, cross-window delivery, or `MessagePort`. Calls are watchable;
- **matchMedia** (M11-42) — a static MediaQueryList-shaped result for a bounded
  query language (media types, comma lists, `not` / `only` / `and`,
  width/height, orientation, and fixed desktop capabilities). Listener methods
  are no-ops; there are no dynamic viewport changes or `change` events. The
  access-trace step 5g backs returned lists with cached HostObjects while
  keeping values, query evaluation, `onchange`, and non-native
  `matchMedia.toString()` behavior unchanged;
- **dialogs** (M11-36) — deterministic no-op `alert()` / `confirm()` /
  `prompt()` / `print()` globals returning `undefined` / `false` / `null` /
  `undefined`; no UI, blocking, Python callback, or page mutation. Calls are
  watchable;
- **timers** — `setTimeout` / `clearTimeout` / `setInterval` / `clearInterval`
  (manual-pump only);
- **virtual performance clock & Performance interface** (M11-31, M11-37, BOM-09) —
  `window.performance` is a native `Performance` `EventTarget` instance (`22/22`
  members, `addEventListener` / `removeEventListener` / `dispatchEvent` / `when`
  inherited from `EventTarget.prototype`). `performance.now()` reports the
  M11-29/M11-30 facade clock (`Page.event_loop_time_ms`), and
  `performance.timeOrigin` is the virtual epoch `0` (`Date` remains V8's wall
  clock). `performance.mark()` / `new PerformanceMark()` / `performance.measure()`
  / `getEntries()` / `getEntriesByName()` / `getEntriesByType()` / `clearMarks()`
  / `clearMeasures()` produce native `PerformanceMark` and `PerformanceMeasure`
  (`PerformanceEntry`) instances with structured-cloned `detail` and weak-wrapper
  GC reclamation; `clearResourceTimings()`, `setResourceTimingBufferSize()`,
  `onresourcetimingbufferfull`, `toJSON()`, `interactionCount` (`0`),
  `PerformanceNavigation`, `PerformanceTiming`, `EventCounts` (36 deterministic
  zeroed keys), and private `MemoryInfo` (`performance.memory`) expose
  deterministic offline constants. `PerformanceObserver`, live network resource
  entries, and `performance.timeline` remain absent;
- **Crypto and digest** (M11-33, BOM-10 digest slice) — native `Crypto`
  with OS-backed `getRandomValues`, secure-only `randomUUID` / stable `subtle`,
  and native `SubtleCrypto` / `CryptoKey` interface shape. `digest()` executes
  SHA-1/256/384/512 through pinned TF-PSA-Crypto 1.1.2; `SubtleCrypto.supports`
  reports only supported digest algorithms. Other 16 SubtleCrypto operations
  reject the explicit digest-only profile after receiver/minimum-arity checks;
  key import/export/generation, AES/RSA/EC/HMAC/KDF and encapsulation execution
  remain absent. Native computation is synchronous with GIL released; Promise
  reactions use the Page job pump. Names/descriptors/errors/monitoring and known
  profile differences are frozen in `docs/bom_10_digest.md` / its report;
- **structuredClone** (M11-38) — cycle/identity-preserving clones of
  primitives (including BigInt), plain objects, arrays, boxed
  Boolean/Number/String/BigInt objects, `Date`, `Map`, `Set`, `ArrayBuffer`,
  TypedArrays, and `DataView`; views keep their byte offset and share the
  cloned backing buffer. Functions, symbols, promises, weak collections,
  RegExp/Error objects, shared buffers, proxies, DOM/host objects, and the
  global object throw a JS `TypeError`; transfer lists are absent;
- **Scheduler & TaskController** (M11-40, BOM-09) — native `Scheduler`
  (`scheduler.postTask(callback, options?)` and `scheduler.yield()`),
  `TaskController` (extends `AbortController`), `TaskSignal` (extends
  `AbortSignal`, with `TaskSignal.any(signals, init?)` and transitive priority
  propagation), and `TaskPriorityChangeEvent` (extends `Event`). Tasks run on
  the explicit deterministic timer/facade queue across 6 priority ranks
  (`user-blocking`, `user-visible`, `background` continuations and tasks),
  supporting `[EnforceRange]` `delay`, dynamic `TaskSignal` priority updates,
  `AbortSignal` pre-abort/queued cancellation, and V8 continuation-preserved
  `yield()` task attribution across `async`/`await` microtasks. Automatic
  background execution remains absent;
- **navigator storage/permissions** (M11-43, M11-44, BOM-10) — secure-only
  native StorageManager with stable identity, Promise estimate (usage 0, quota
  10737418240), persisted/persist false, and getDirectory. Native FileSystem
  directory/file handles execute an origin-partitioned Page memory tree with
  create/lookup/remove/resolve/identity/permission methods and snapshot async
  entries/keys/values. getFile returns an independent empty native File snapshot
  with deterministic metadata; write streams and move explicitly reject
  NotSupportedError. Same-origin reload retains data, different origins/Pages
  isolate it, disposal clears it, and wrappers use weak GC lifetime. Bounded
  origin parsing, MIME, File shape and other profile differences are documented
  in `docs/bom_10_storage.md` / its report. No host filesystem or disk persistence.
  Navigator.permissions remains the prior bounded plain-object query profile
  with prompt state and native access tracing; permission UI is not implemented;
- **plugin/MIME metadata (`2026-11-29`, locally verified)** — native PluginArray,
  Plugin, MimeTypeArray and MimeType interfaces/instances replace the old frozen
  navigator arrays. The existing pdfViewerEnabled=false default exposes empty
  native collections; true exposes the captured five PDF plugins and two MIME
  types. Native getters, item/namedItem/refresh, indexed/named lookup, descriptors,
  mutation rules, iterators and measured identities follow Chrome references.
  Fresh per-Plugin MIME wrappers are GC-reclaimed. Truthy refresh records a bounded
  reload intent only. No actual PDF rendering, plugin installation or executed
  navigation is added. navigator.javaEnabled() still returns false. Boundary and
  validation: `docs/plugin_collections.md`; prior interface-only stage:
  `docs/plugin_interface.md`;
- **microtasks** — `queueMicrotask(callback)` (M11-4), drained only by
  `Page.run_jobs()` (the same queue `Promise` reactions use). A non-callable
  argument throws a JS `TypeError`; callbacks run FIFO, may enqueue further
  microtasks in the same checkpoint, and a throwing callback is swallowed;
- **MutationObserver** (M11-5) — `new MutationObserver(callback)` with
  `observe(target, options)` / `disconnect()` / `takeRecords()`. Records cover
  `childList` + `attributes` (with `subtree` / `attributeOldValue` /
  `attributeFilter`), are queued in mutation order, and are delivered only by
  `Page.run_jobs()`; element, Text/Comment, DocumentFragment, and document
  targets are accepted. M11-48 activates `characterData` /
  `characterDataOldValue`; record fields have native GET/SET monitoring while records remain plain objects (no `MutationRecord`
  global); observer state is per generation;
- **event subclasses** (M11-6) — `CustomEvent` (`detail`), `MouseEvent`
  (`clientX` / `clientY` / `button` / `buttons`), `KeyboardEvent` (`key` /
  `code` / `repeat`), and `FocusEvent` (`relatedTarget`), using the existing
  dispatch/bubbling model. PRES-01 inserts `UIEvent.prototype` between Event
  and the Mouse/Keyboard/Focus prototypes in the local candidate;
- **event cancellation** (M11-9) — `cancelable` / `defaultPrevented`,
  `preventDefault()`, and `stopImmediatePropagation()`; `dispatchEvent` returns
  `false` for a canceled cancelable event;
- **event capture + listener options** (M11-11) — the capturing phase
  (window → document → ancestors), `eventPhase` (0/1/2/3), and
  `addEventListener` `capture` / `once` / `passive` options. Capture runs even
  for non-bubbling events; `once` removes before the call and `passive`
  suppresses `preventDefault` for that invocation. Default actions and `signal`
  options remain absent; M11-51 and the PRES-01 local candidate supply the
  approved IDL `on*` handler sets;
- **Web Storage** (M11-7) — `localStorage` / `sessionStorage` as independent,
  insertion-ordered, per-Page in-memory stores (`getItem` / `setItem` /
  `removeItem` / `clear` / `key` / read-only `length`); entries survive
  `Page.load()` of one Page but there is no disk persistence, origin keying,
  `storage` events, or cross-Page sharing;
- **Blob / File / FileReader** (M11-8) — immutable `Blob` / `File` byte value
  objects (`size` / `type` / `name` / `lastModified`, `slice`, Promise-returning
  `text` / `arrayBuffer`) and a minimal `FileReader` whose
  `readAsText` / `readAsArrayBuffer` complete on `Page.run_jobs()` with
  `loadstart` / `load` / `loadend` / `abort` listener events; no network,
  filesystem, object-URL, progress, or data-URL surface;
- **classList / toggleAttribute** (M11-10) — `element.classList`
  (`contains` / `add` / `remove` / `toggle` / `replace` / `item` / `length` /
  `value`, a fresh plain object per access) and
  `element.toggleAttribute(name, force?)`, both feeding the MutationObserver
  attribute hooks;
- **attribute API** (M11-12) — writable `id` / `className` property setters
  (they update the dedicated fields and queue attribute records like
  `setAttribute`), `hasAttributes()`, and `getAttributeNames()` (id/class first,
  then the remaining raw names ASCII-sorted). The implemented PRES-02 extension
  adds live DOMStringMap/NamedNodeMap/Attr views and namespace-aware operations
  as described above; this does not claim full reflection for every HTML interface;
- **tree editing + node navigation** (M11-13, extended M11-48/M11-49) —
  `replaceChild()`, `remove()`, `hasChildNodes()`, and raw `firstChild` /
  `lastChild` / `previousSibling` / `nextSibling` aliases. M11-48 makes the raw
  aliases span Element/Text/Comment nodes and adds `childNodes` (all kinds) vs
  `children` (elements); DocumentFragment insertion moves the fragment's
  children and empties it. M11-49 adds `append` / `prepend` / `replaceChildren`
  (Element + Fragment), `before` / `after` / `replaceWith` (Element/Text/
  Comment), node-or-string arguments, and pinned mutation records;
- **HTML strings** (M11-49) — writable Element `innerHTML` / `outerHTML`
  (`outerHTML` no-op on a parentless element), `insertAdjacentHTML` /
  `insertAdjacentElement` / `insertAdjacentText`, deterministic serialization
  (id/class first, remaining attributes sorted, escaped values, void elements,
  comments, raw script/style text), and bounded entity decoding in text/RCDATA/
  attributes. Fragment-inserted scripts stay inert; parsed controls are
  initialized; adjacent runtime Text nodes are not auto-merged;
- **node creation** (M11-48) — `document.createTextNode(data)` /
  `document.createComment(data)` return CharacterData nodes (`nodeType`
  3/8, `nodeName` `#text`/`#comment`, writable `data`/`nodeValue`/`textContent`,
  UTF-16 `length`, empty `childNodes`, raw sibling navigation);
  `document.createDocumentFragment()` returns a detached container with
  `childNodes` / `children` / first/last members, live `textContent`, tree
  editing, and `querySelector` / `querySelectorAll` / `getElementById`.
  `textContent` is live over Text descendants (comments excluded); assignment
  replaces children with zero or one Text node. Text/Comment/Fragment do not
  expose EventTarget methods in this slice;
- **clone / equality** (M11-14) — detached `cloneNode(deep?)`, identity
  `isSameNode()`, and structural `isEqualNode()`;
- **URL.searchParams** (M11-15) — a `URLSearchParams` snapshot of the URL's
  `search`; mutating the snapshot does not update the URL. URL fields remain
  read-only;
- **select extension** (M11-16, M11-22) — `select.options` (plain array),
  writable `selectedIndex` (single-select; `-1` clears), read-only
  `multiple` / `size`, read-only `length`, and `item(index)` / `namedItem(name)`
  lookups. No writable `length`, option-collection methods, or multi-select;
- **form-control attribute reflection** (M11-18, M11-21) — input `type` /
  `disabled` / `readOnly` / `placeholder` / `name` / `required`, button
  `type` / `disabled` / `name`, textarea `name` / `required` / `disabled` /
  `readOnly` / `placeholder`, select `name` / `required` / `disabled`,
  `form.encoding` (alias of the runtime `enctype` slot), and `option.label` /
  read-only `index`. Reflected writes queue MutationObserver attribute records;
- **query extensions** (M11-19, M11-20) — multi-token
  `getElementsByClassName` at document and element level (the element form is
  descendants-only), plus `document.getElementsByName`. The compatibility repair
  changes tag/class queries to live HTMLCollection with item/namedItem/iteration;
  getElementsByName retains its historical Array snapshot;
- **selector engine** (M11-34) — document/element `querySelector[All]`,
  `matches()`, and `closest()` share selector lists, compound selectors,
  descendant / child / adjacent-sibling / general-sibling combinators, attribute
  selectors, and `*`. Names are case-insensitive, values case-sensitive; the
  element-scoped queries include the root itself. Pseudo-classes/elements,
  escapes, namespaces, and `i`/`s` flags remain unsupported; pseudo-classes are
  deferred to a later selector slice;
- **document metadata** (M11-23) — read-only `characterSet` / `contentType` /
  `compatMode` / `referrer` / `domain` / `visibilityState` / `hidden` /
  `activeElement`, plus `hasFocus()` (always `false`). No focus, visibility, or
  navigation machinery;
- **document.cookie** (M11-46) — writable, access-traced property backed by a
  deterministic per-Page in-memory jar: first `name=value` pair per assignment,
  insertion/update ordering, ASCII OWS trimming, case-insensitive attributes,
  `max-age <= 0` / epoch `expires` deletion, and ordinary `ToString` coercion.
  `path` / `domain` / `secure` / `SameSite` are accepted and ignored. The jar
  survives `load()` and is isolated per `Page`; there is no HTTP integration,
  origin/path filtering, wall-clock expiry, persistence, or cookie store;
- **document identity** (M11-47) — writable `document.title` (coerced with
  `ToString`; reflected into the first parsed `<title>` element's
  `textContent`; no title-element creation, reset by `load()`), plus read-only
  `documentURI` / `baseURI` (the current base URL; no `<base href>`),
  `defaultView` (`=== window` / `globalThis`, single context), and `location`
  (the same `LocationHost` as the global `location`; no navigation). All are
  access-traced; strict assignment to the read-only aliases throws;
- **animation frames** — `requestAnimationFrame` / `cancelAnimationFrame` (M11-2,
  manual-pump only via `Page.run_animation_frame()`, and driven by the M11-30
  facade at fixed 16ms virtual frames). A separate FIFO queue from the timers,
  with its own handle space; M11-31 passes the current virtual timestamp as the
  callback's only argument, and a re-request lands in the next frame. No real
  clock;
- **idle callbacks** — `requestIdleCallback` / `cancelIdleCallback` (M11-3,
  manual-pump only via `Page.run_idle_callbacks()`, and driven by the M11-30
  facade when no timer/frame is due). Another separate FIFO queue with its own
  handle space; a re-request lands in the next round. The callback receives a
  minimal `IdleDeadline`-style object (`didTimeout` always `false`,
  `timeRemaining()` a fixed 50ms) — deterministic, since there is no real clock.
  `options.timeout` is type-validated but has **no** firing semantics;
- **events** — the `Event` constructor plus `addEventListener` /
  `removeEventListener` / `dispatchEvent` on `window`, `document`, and
  elements; M11-51 adds bounded Window IDL event handler attributes
  (`window.onload` / `onerror` / `onmessage` / lifecycle and messaging `on*`
  names) with function-or-null accessors, post-listener invocation at target
  and in bubbling, `return false` cancellation, and per-generation reset.
  PRES-01 expands native IDL handlers to the reference-inventoried Window,
  Document and HTML element name sets, with per-generation storage, synthetic
  dispatch and cancellation. Defining-prototype ownership is preserved;
  inline HTML `on*` parsing, automatic device/error/unhandled-rejection events,
  the special legacy `onerror` signature and default actions remain absent.
  The earlier clear-to-null behavior for non-callable objects remains a declared
  profile difference;
- **`document`** — `URL` / `title` / `readyState` / `documentElement` / `head` /
  `body` / `currentScript` / `scripts` / `children` / `forms` / `images` / `links` /
  `anchors` / `embeds` / `applets`, the M11-23 metadata (`characterSet` /
  `contentType` / `compatMode` / `referrer` / `domain` / `visibilityState` /
  `hidden` / `activeElement` / `hasFocus()`), `getElementById` /
  `querySelector` / `querySelectorAll` / `getElementsByTagName` /
  `getElementsByClassName` / `getElementsByName` / `createElement`, and the
  M11-48 `createTextNode` / `createComment` / `createDocumentFragment`, plus the
  compatibility repair's appendChild/removeChild/insertBefore/replaceChild and
  V8-undetectable live document.all;
  `document.children` stays element-only. The Web IDL repair adds Document's
  Node identity, childNodes and Node operations, with the document as the parent
  of its root nodes. PRES-02 adds `createElementNS` / `createAttribute` /
  `createAttributeNS` / `getElementsByTagNameNS` / `importNode` / `adoptNode` and
  inherited root/normalization/position helpers in its local candidate. Earlier
  release verification is recorded above; PRES-02 local acceptance is recorded
  above; PRES-02 is included in the verified combined PRES/WIN build.
- **elements** — the minimal node surface (`tagName` / `nodeName` / `nodeType` /
  `nodeValue` (null) / `id` / `className` / live `textContent` / `parentNode` /
  `childNodes` / `children`), connectivity and structural navigation
  (`ownerDocument` / `isConnected` / `parentElement` / element sibling and
  first/last element-child members / `childElementCount`, plus raw
  `firstChild` / `lastChild` / `previousSibling` / `nextSibling` and
  `hasChildNodes()` since M11-13), attributes (`getAttribute` /
  `hasAttribute` / `setAttribute` / `removeAttribute`, plus writable
  `id` / `className`, `hasAttributes()`, and `getAttributeNames()` since
  M11-12), tree editing (`appendChild` / `removeChild` / `insertBefore`, plus
  `replaceChild` / `remove` since M11-13), `cloneNode` / `isSameNode` /
  `isEqualNode` since M11-14, subtree queries, and `contains` / `matches` /
  `closest`. PRES-02 adds live `dataset` / `attributes`, Attr/namespace metadata
  and operations, `getElementsByTagNameNS`, and the shared Node
  `getRootNode` / `normalize` / `compareDocumentPosition` methods;
- **form surface**, exposed only on the relevant tags — `<form>`: `elements` /
  `reset()` / `submit()` / `requestSubmit()` / `method` / `action` / `enctype` /
  `encoding` (M11-18 alias) / `target` / `noValidate`; controls: `form`,
  `value`, `checked`, `defaultValue`, `defaultChecked`; `<input>`: `type` /
  `disabled` / `readOnly` / `placeholder` / `name` / `required`
  (M11-18/M11-21); `<button>`: `type` / `disabled` / `name` (M11-18/M11-21);
  `<textarea>`: `name` / `required` / `disabled` / `readOnly` / `placeholder`
  (M11-21); `<select>`: `options` / `length` / `selectedIndex` / `multiple` /
  `size` / `item` / `namedItem` / `name` / `required` / `disabled`
  (M11-16/M11-21/M11-22); `<option>`: `value` / `selected` / `text` /
  `defaultSelected` / `label` / `index` (M11-18);
- **form validation** (M11-32) — on each control: `willValidate` (read-only),
  `validity` (fresh read-only flags), `validationMessage`, `checkValidity()` /
  `reportValidity()`, and `setCustomValidity(message)`; on `<form>`:
  `checkValidity()` / `reportValidity()` over `elements`. Supported constraints:
  `required`, `minlength` / `maxlength`, email/URL `typeMismatch`, and custom
  errors. Unsupported flags stay `false`; invalid controls receive a
  target-only, non-bubbling `invalid` event. No native UI, pattern/min/max/step,
  radio-group semantics, or `ValidityState` global;
- **web-platform globals (M8)** — `TextEncoder` / `TextDecoder` (UTF-8 only),
  `URL` (with the non-live `searchParams` snapshot since M11-15),
  `URLSearchParams`, `atob` / `btoa`.

`hostProbe` is M2-1 framework infrastructure, not a stable API.

Deliberate shape of this DOM (M11-48/M11-49): Element, Text, Comment, and
DocumentFragment nodes share one live tree; `textContent` is computed live and
whitespace text nodes are preserved; HTML fragments round-trip through a
deterministic serializer with bounded entity decoding; XML CDATA, doctype nodes,
and general XML parsing remain outside the bounded parser. Document now has
Node identity and the approved standalone native constructors are implemented.
Tag/class queries are live HTMLCollection objects. Other historical
collections retain their Array contracts. Native node wrappers have stable
identity per generation. Selectors match elements only and support the M11-34
subset (lists, compound selectors, combinators, attribute selectors, `*`) but not
pseudo-classes/elements, escapes, namespace-qualified selectors, or `i`/`s` flags.
PRES-02 provides live attribute views and namespace-aware DOM methods; complete
HTML-interface attribute reflection is still outside the bounded surface.
HTML interface prototypes now provide tag
identity and the implemented form-control and meta/script/anchor attributes.
A `<script>` inserted into the tree stays **inert**.
`form.submit()` / `requestSubmit()` are callable no-ops. Form validation is the
bounded M11-32 subset above, not the full HTML constraint-validation algorithm.
Crypto includes OS randomness and the BOM-10 four-SHA digest subset. Other
SubtleCrypto operations have native shape but explicitly reject the unsupported
execution profile; see `docs/bom_10_digest.md` before assuming wider behavior.

## 4. Standing exclusions

Execution exclusions include HTTP/WebSocket transport, automatic resource
loading, executed history traversal/cross-document navigation, JavaScript→Python callbacks, a Python-side
DOM or event API (`Page.document`), CDATA/doctype nodes, layout and geometry.
The Web IDL repair provides explicit offline fetch rejection and Worker
constructor failure. XHR-01 supersedes the earlier XHR constructor failure with
a native shape/monitoring host and inert request-method placeholders; `send`
prints safe arguments through debug tracing and returns undefined. XHR state
transitions, HTTP, response delivery and automatic transfer events remain absent
(`docs/xml_http_request_shape.md`). BIND-01's shared release SDK retains the historical withdrawn
`open` profile. The user-authorized PRES-03 candidate exposes native `open` with
explicit NotSupportedError; actual Window opening remains unavailable. Live tag/class collections
and offline navigation intents are available. `iv8` also exports no browser symbol at module level —
`test/test_scope_exclusions.py` guards this.

PRES-02 adds inert HTML DOMParser and same-context document moves in its local
candidate; it does not add XML parsing, XMLSerializer, cross-isolate adoption,
resource execution, navigation or rendering.

Nuance since M11-1: the page reports configurable `screen` / `window` **dimension
values**, but there is still no layout engine and nothing consumes those numbers
— they are reported values only. M11-42 adds a bounded `matchMedia` evaluator
over those reported dimensions; it is not a CSS/media-query engine. M11-1 also makes the `navigator`
identity values configurable, which is a *deterministic baseline* facility, not
fingerprint simulation or randomization: a page reports exactly what the caller
configured. PRES-01 adds configured UAData and inactive UserActivation in its
local candidate; it does not measure a real device or supply a browser capture.
Canvas/WebGL rendering remains unavailable.

Also still excluded: a real clock, background threads, and any automatic event loop.
The M2–M11 queues remain available as explicit pumps — `run_timers()`,
`run_jobs()` (microtasks, including `queueMicrotask` since M11-4,
`MutationObserver` delivery since M11-5, and `FileReader` completion since
M11-8), `run_animation_frame()` (M11-2), and `run_idle_callbacks()` (M11-3).
M11-29 adds a **deterministic, synchronous facade** over timers + microtasks:
`tick()` / `advance()` / `run_until_idle()` advance a virtual clock and drain
microtasks after each task. M11-30 extends the same facade to drive
`requestAnimationFrame` at fixed 16ms virtual frame boundaries and
`requestIdleCallback` one round at a time when no timer/frame is due; every task
is followed by a microtask checkpoint. M11-31 exposes that same virtual clock to
JS as `performance.now()` and passes it to rAF callbacks. It is still only
driven by explicit Python calls: there is no background loop, no **real** clock,
and no vsync. The legacy one-queue pumps remain available and independent.
`IdleDeadline.timeRemaining()` remains a constant and `options.timeout` never
fires. M11-40 and BOM-09 schedule `scheduler.postTask` and `scheduler.yield` on
that same explicit priority-ranked timer queue (with `TaskController` /
`TaskSignal` / `AbortSignal` support); they do not add an automatic background
loop. Crypto random (M11-33)
is the one intentional non-deterministic surface; it does not affect the virtual
clock.

## 5. Milestone map

| Milestone | Theme | Authoritative doc |
|---|---|---|
| WIN-MON-01 | Scoped native get/set/call monitoring for 49 PRES-03 globals, both call channels for 22 callable globals/shell methods, and declared shell accessors; implemented, locally accepted; release verification in `docs/bom_release_report.md` | `docs/window_monitoring.md` |
| PRES-03 | Typed presence for 49 ordinary Window names, private prototype shells, reused rAF and bounded event/reportError; implemented, local acceptance passed; release verification is in `docs/bom_release_report.md`; 821 global interfaces excluded | `docs/presence_03_window.md` |
| PRES-02 | DOM logic/reflection with native attribute interfaces, namespace/tree helpers, import/adopt and inert HTML DOMParser; locally accepted, release verification in `docs/bom_release_report.md` | `docs/presence_02_dom.md` / report |
| PRES-01 | Presence-first offline BOM/events with unified native prototypes; previous local acceptance, release verification in `docs/bom_release_report.md` | `docs/presence_01_bom_events.md` |
| M1 | `JSContext` execution kernel | `docs/api_contract.md`, `docs/architecture.md` |
| BOM-09 | Native `Performance` (`22/22`), `Console` (`25/25`), and `Scheduler` (`2/2` with `TaskController`/`TaskSignal`/`TaskPriorityChangeEvent`); implemented, local macOS arm64 validated; cross-platform release verification pending | `docs/bom_09_related_bom.md`, `docs/bom_09_related_bom_report.md` |
| BOM-08 | Native `Observable`, `Subscriber`, `AbortController`, `AbortSignal`, and `EventTarget.prototype.when` (`connection`/`orientation`/`visualViewport` complete; 12-lane release verified) | `docs/bom_08_observable_when.md`, `docs/bom_08_observable_when_report.md`, `docs/bom_08_release_report.md` |
| BOM-07 | Final 10 `Navigator` members (`70/70` secure) plus `DOMRect`/`DOMRectReadOnly`, `ServiceWorkerContainer`, `StorageBucketManager`, `MediaDevices` | `docs/bom_07_remaining_navigator.md`, `docs/bom_07_remaining_navigator_report.md` |
| BOM-06 | Secure `Navigator` device, WebXR, WebGPU, and Presentation objects (`60/70` secure) | `docs/bom_06_device_objects.md`, `docs/bom_06_device_objects_report.md` |
| BOM-05 | `Navigator` permission, lock, session, and media-capability objects (`53/70` secure) | `docs/bom_05_permission_objects.md`, `docs/bom_05_permission_objects_report.md` |
| BOM-04 | Secure `Navigator.prototype` methods (`45/70` secure), constructible `DOMException`, ClearKey EME | `docs/bom_04_navigator_methods.md`, `docs/bom_04_navigator_methods_report.md` |
| BOM-03 | Native legacy quota aliases, callbacks and required DOMError dependency; local acceptance and release status separated | `docs/bom_03_legacy_quota.md`, `docs/bom_03_legacy_quota_report.md`, `docs/bom_03_release_report.md` |
| BOM-02 | Secure related-app inspection and native vibration argument conversion in the offline/inactive Page profile; local and release evidence tracked separately | `docs/bom_02_navigator.md`, `docs/bom_02_navigator_report.md` |
| BOM-01 | Offline Navigator capability queries and native connection/orientation/viewport event foundations; local acceptance and release status tracked separately | `docs/bom_01_capabilities.md`, `docs/bom_01_capabilities_report.md` |
| TAG-MON-01 | Existing runtime Symbol.toStringTag direct/Reflect.get reads; native data shape retained, dynamic-Proxy provenance limits explicit | `docs/symbol_to_string_tag_monitoring.md`, `docs/symbol_to_string_tag_monitoring_report.md` |
| TOSTRING-MON-01 | Function/Object.prototype.toString CALL monitoring; raw receivers, cached calls, native interposer limits explicit | `docs/to_string_monitoring.md`, `docs/to_string_monitoring_report.md` |
| XHR-01 | Native XMLHttpRequest / EventTarget / Upload shape and monitoring; inert send/request methods, no transport | `docs/xml_http_request_shape.md`, `docs/xml_http_request_shape_report.md` |
| M2 | `Page`, globals, timers, load model, minimal document/element, targeted mutation | `docs/m2_1_*` … `docs/m2_8_*` |
| M3 | Scripts, lifecycle, events, ready-state, `currentScript`, attributes, script types | `docs/m3_summary.md` |
| M4-A | Query collections, `createElement`, tree editing, attribute writes, subtree queries, connectivity, bubbling | `docs/m4_a_summary.md` |
| M4-B | Structural navigation, `contains` / `matches` / `closest`, document collections, class query | `docs/m4_b_summary.md` |
| M5 | Form controls, owner form, control values, single-select model | `docs/m5_summary.md` |
| M6 | `form.reset()` and the `default*` reset baselines | `docs/m6_summary.md` |
| M7 | Submission entry points and submission metadata | `docs/m7_summary.md` |
| M8 | Web-platform globals — encoding, URL, query params, Base64 | `docs/m8_summary.md` |
| M9 | Inspector attach base, host-method + `Reflect.get`/`.has` monitoring | `docs/m9_summary.md` |
| M10-1 | `Reflect.ownKeys` monitoring | `docs/m10_1_watch_reflect_ownkeys.md` |
| M10-2 | `Object.keys` monitoring | `docs/m10_2_watch_object_keys.md` |
| M11 | compatibility-first line — planning | `docs/m11_compatibility_plan.md` |
| M11-1 | configurable host-environment baseline (`navigator` / `screen` / `window` dimensions) | `docs/m11_1_host_environment.md` |
| M11-2 | `requestAnimationFrame` / `cancelAnimationFrame` + `Page.run_animation_frame()` | `docs/m11_2_animation_frames.md` |
| M11-3 | `requestIdleCallback` / `cancelIdleCallback` + `Page.run_idle_callbacks()` | `docs/m11_3_idle_callbacks.md` |
| M11-4 | `queueMicrotask` (drained by `Page.run_jobs()`) — verified 2026-10-27 | `docs/m11_4_queue_microtask.md`, `docs/m11_4_report.md` |
| M11-5 | `MutationObserver` (childList/attributes/subtree; `run_jobs()` delivery) — verified 2026-10-28 | `docs/m11_5_mutation_observer.md`, `docs/m11_5_report.md` |
| M11-6 | event subclasses (`CustomEvent` / `MouseEvent` / `KeyboardEvent` / `FocusEvent`) — verified 2026-10-28 | `docs/m11_6_event_subclasses.md`, `docs/m11_6_report.md` |
| M11-7 | Web Storage (`localStorage` / `sessionStorage`, per-Page in-memory) — verified 2026-10-28 | `docs/m11_7_web_storage.md`, `docs/m11_7_report.md` |
| M11-8 | `Blob` / `File` / `FileReader` (`run_jobs()` delivery) — verified 2026-10-28 | `docs/m11_8_blob_file_reader.md`, `docs/m11_8_report.md` |
| M11-9 | event cancellation (`preventDefault` / `stopImmediatePropagation`) — verified 2026-10-28 | `docs/m11_9_event_cancellation.md`, `docs/m11_9_report.md` |
| M11-10 | `classList` / `toggleAttribute` — verified 2026-10-28 | `docs/m11_10_class_list.md`, `docs/m11_10_report.md` |
| M11-11 | event capture phase, `eventPhase`, `capture` / `once` / `passive` — verified 2026-10-28 | `docs/m11_11_event_capture.md`, `docs/m11_11_report.md` |
| M11-12 | writable `id` / `className`, `hasAttributes()` / `getAttributeNames()` — verified 2026-10-28 | `docs/m11_12_17_dom_web_batch.md`, `docs/m11_12_17_report.md` |
| M11-13 | `replaceChild` / `remove` / `hasChildNodes` + raw sibling aliases — verified 2026-10-28 | `docs/m11_12_17_dom_web_batch.md`, `docs/m11_12_17_report.md` |
| M11-14 | `cloneNode` / `isSameNode` / `isEqualNode` — verified 2026-10-28 | `docs/m11_12_17_dom_web_batch.md`, `docs/m11_12_17_report.md` |
| M11-15 | `URL.searchParams` snapshot — verified 2026-10-28 | `docs/m11_12_17_dom_web_batch.md`, `docs/m11_12_17_report.md` |
| M11-16 | `select.options` / `selectedIndex` / `multiple` / `size` — verified 2026-10-28 | `docs/m11_12_17_dom_web_batch.md`, `docs/m11_12_17_report.md` |
| M11-17 | nested `Page(environment=...)` + `Page.get_defaults()` — verified 2026-10-28 | `docs/m11_12_17_dom_web_batch.md`, `docs/m11_12_17_report.md` |
| M11-18 | form-control attribute reflection (`input` / `button` / `form.encoding` / `option.label` / `index`) — verified 2026-10-28 | `docs/m11_18_form_control_reflection.md`, `docs/m11_18_report.md` |
| M11-19 | multi-token class queries + element-level `getElementsByClassName` — verified 2026-10-28 | `docs/m11_19_23_dom_form_batch.md`, `docs/m11_19_23_report.md` |
| M11-20 | `document.getElementsByName` — verified 2026-10-28 | `docs/m11_19_23_dom_form_batch.md`, `docs/m11_19_23_report.md` |
| M11-21 | extended form reflection (`name` / `required`, textarea/select) — verified 2026-10-28 | `docs/m11_19_23_dom_form_batch.md`, `docs/m11_19_23_report.md` |
| M11-22 | select `length` / `item` / `namedItem` — verified 2026-10-28 | `docs/m11_19_23_dom_form_batch.md`, `docs/m11_19_23_report.md` |
| M11-23 | document metadata + `hasFocus()` — verified 2026-10-28 | `docs/m11_19_23_dom_form_batch.md`, `docs/m11_19_23_report.md` |
| M11-24 | navigator metadata (`languages` / `onLine` / `cookieEnabled` / `hardwareConcurrency`) — verified 2026-10-28 | `docs/m11_24_28_host_environment_batch.md`, `docs/m11_24_28_report.md` |
| M11-25 | screen `colorDepth` / `pixelDepth` — verified 2026-10-28 | `docs/m11_24_28_host_environment_batch.md`, `docs/m11_24_28_report.md` |
| M11-26 | window `outerWidth` / `outerHeight` / `screenX` / `screenY` — verified 2026-10-28 | `docs/m11_24_28_host_environment_batch.md`, `docs/m11_24_28_report.md` |
| M11-27 | navigator identity fields — verified 2026-10-28 | `docs/m11_24_28_host_environment_batch.md`, `docs/m11_24_28_report.md` |
| M11-28 | extended console methods — verified 2026-10-28 | `docs/m11_24_28_host_environment_batch.md`, `docs/m11_24_28_report.md` |
| M11-29 | deterministic event-loop facade (`tick` / `advance` / `run_until_idle` / `event_loop_time_ms`) — verified 2026-10-29 | `docs/m11_29_event_loop_facade.md`, `docs/m11_29_report.md` |
| M11-30 | rAF/idle integration into the event-loop facade (16ms virtual frames, idle rounds) — verified 2026-10-29 | `docs/m11_30_frame_idle_facade.md`, `docs/m11_30_report.md` |
| M11-31 | virtual `performance.now()` / `timeOrigin` + rAF timestamps — verified 2026-10-29 | `docs/m11_31_32_perf_validation_batch.md`, `docs/m11_31_32_report.md` |
| M11-32 | minimal form constraint validation (`willValidate` / `validity` / `checkValidity()` / `setCustomValidity()`, `invalid` events) — verified 2026-10-29 | `docs/m11_31_32_perf_validation_batch.md`, `docs/m11_31_32_report.md` |
| M11-33 | OS-backed `crypto.getRandomValues()` / `randomUUID()` (platform CSPRNG) — verified 2026-10-29 | `docs/m11_33_crypto_random.md`, `docs/m11_33_report.md` |
| M11-34 | CSS selector engine expansion (lists, compound/attribute selectors, combinators, `*`) — verified 2026-10-29 | `docs/m11_34_selector_engine.md`, `docs/m11_34_report.md` |
| M11-35 | deterministic BOM metadata completion (window/screen/navigator; 36-key environment) — verified 2026-10-30 | `docs/m11_35_bom_metadata.md`, `docs/m11_35_report.md` |
| M11-36..M11-40 | BOM completion batch (dialogs, performance timeline, structuredClone, single-context window metadata, scheduler.postTask) — verified 2026-10-30 | `docs/m11_36_40_bom_completion.md`, `docs/m11_36_40_report.md` |
| M11-41..M11-45 | BOM viewport/media/device metadata (visualViewport, matchMedia, navigator.storage/permissions, legacy navigator metadata) — verified 2026-10-30 | `docs/m11_41_45_bom_extras.md`, `docs/m11_41_45_report.md` |
| M11-46 | `document.cookie` — deterministic per-Page in-memory jar, access-traced, first Document slice of the common-API track — verified 2026-11-02 | `docs/m11_46_document_cookie.md`, `docs/m11_46_report.md` |
| M11-47 | Document identity — writable `document.title` + `documentURI` / `baseURI` / `defaultView` / `location` aliases — verified 2026-11-02 | `docs/m11_47_document_identity.md`, `docs/m11_47_report.md` |
| M11-48 | Node foundation — Text/Comment/DocumentFragment nodes, live `textContent`, `characterData` mutation records — verified 2026-11-03 | `docs/m11_48_node_foundation.md`, `docs/m11_48_report.md` |
| M11-49 | HTML string APIs and variadic tree methods — innerHTML/outerHTML/insertAdjacent*, append/prepend/before/after/replaceWith/replaceChildren, entity decoding — verified 2026-11-03 | `docs/m11_49_html_strings.md`, `docs/m11_49_report.md` |
| M11-50 | Window scroll/focus/UI completion — scrollX/scrollY/pageXOffset/pageYOffset (0), no-op scroll/focus/blur/move/resize/stop, writable `status`, BarProps, `clientInformation` alias — verified 2026-11-03 | `docs/m11_50_window_completion.md`, `docs/m11_50_report.md` |
| M11-51 | Window event handler attributes — bounded `window.on*` accessors, install/replace/clear, at-target/bubbling invocation, `return false` cancellation, per-generation reset — verified 2026-11-03 | `docs/m11_51_window_event_handlers.md`, `docs/m11_51_report.md` |
| M11-52 | Window messaging — `postMessage` with structured clone, bounded target origins, async FIFO timer delivery, `MessageEvent` (`data`/`origin`/`source`/`ports`) — verified 2026-11-03 | `docs/m11_52_window_messaging.md`, `docs/m11_52_report.md` |
| Post-M11 host access trace (steps 1–4 + complete step-5 object groups + steps 6a–7) | native HostObject get/set/call trace + missing-property probes + `get_method` references + `delete`/`own_keys`/`define_property` request events + explicit `has`/`get_own_property_descriptor` query events + Reflect target metadata + performance/crypto/Storage/permissions/matchMedia/window callbacks and getters + window metadata/alias accessors + nested/visualViewport accessors and methods + navigator.storage manager calls + navigator.permissions query/status accesses + matchMedia result accesses + legacy navigator metadata + primitive value/argument/return summaries + synchronous exception metadata + step-7 aggregated report (`start_access_trace` / `stop_access_trace` / `read_access_trace` / `access_trace_report`) — verified 2026-11-02 | `docs/host_access_trace.md`, `docs/host_access_trace_workflow.md` |

Each milestone summary ends with an explicit *frozen out* list. That list is the
authoritative answer to "does this project support X?" — prefer it over inference
from the code.

The `python/iv8/__init__.py` module docstring carries the same milestone-by-milestone
narrative in prose and is kept in sync with these summaries.

## 6. Build and platform reality

- Linux x86-64 is the real release target; the repository records a green Linux wheel
  workflow for cp311–cp314. See `docs/phase9_release_strategy.md`.
- Windows builds with real V8 as well, but is **not** the primary release baseline.
  macOS arm64 now also has a V8-linked release lane (`tools/build_v8_macos.sh` +
  `release-macos.yml`, `macos-15`, `macosx_11_0_arm64`); Intel/x64 and universal2
  are not built. Promoting Windows/macOS remains an open decision
  (`docs/decision_log.md` §C).
- The package exports the same public **shape** in a V8-free skeleton build, where
  `JSContext()` / `JSValue()` / `Page()` raise `RuntimeError`. Check `iv8._v8_linked`
  first: on a skeleton build the runtime tests skip, and only shape/boundary guards
  run. A stale skeleton install in a working venv shows up as widespread
  `AttributeError` failures rather than skips — rebuild before trusting a local
  suite result. See `docs/dev_setup.md`.

## 7. Where to look next

- current implementation status → `docs/current_status.md`
- task queue → `docs/next_tasks.md`
- browser-surface gaps (DOM / BOM) → `docs/dom_bom_gaps.md`
- project-level decisions and open questions → `docs/decision_log.md`
- local build / test setup → `docs/dev_setup.md`
- agent working rules → `AGENTS.md`, `CLAUDE.md`
