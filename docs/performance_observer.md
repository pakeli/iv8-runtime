# PerformanceObserver local compatibility repair — 2026-12-02

## Boundary (locally verified; cross-platform release pending)

ISBNdb's captured parent and Turnstile documents independently stop at a missing
PerformanceObserver constructor. The user requested raw logs, then browser
differences, then repairs. Both logs and the comparison were shown before this
change. This is a general Page API repair, not a claim that an offline Page can
complete Cloudflare verification.

Implement native PerformanceObserver and PerformanceObserverEntryList, with
browser-derived constructor/method/descriptor/receiver shape. Deliver existing
Page performance.mark/measure entries through the manual task pump; support
buffered single-type observation, multiple-type replacement, takeRecords,
disconnect, entry-list filtering and stable start-time sorting. Preserve callback
exceptions without preventing other observers from running. Isolate records by
Page and load generation, and release callbacks/records with their owning realm.

The truthful offline supportedEntryTypes profile is the frozen, stable array
`["mark", "measure"]`. Resource/navigation/rendering timing are not implemented;
unknown observation types are ignored, as in the browser. Do not manufacture
network timings or successful challenge state. Dynamic script loading, iframe
realms, Blob URLs and Worker execution remain separate gaps.

Reference: Chrome 158.0.8127.107, fresh secure local fixture, headless; exact probe
and JSON under test/fixtures/performance_observer. The Performance Timeline
specification is https://w3c.github.io/performance-timeline/ ; observable Chrome
behavior takes precedence where its option handling differs from the draft.
M1 kernel API and ownership architecture remain unchanged.

Task evidence: `/Users/lil/Desktop/iv8-test/isbndb/reverse-records/`.
The manually verified in-app browser reached the registration form, but its
early CDP event buffer was truncated. That success is not an iv8 success or a
complete successful challenge trace.

## Validation

Native build reuses pinned V8 15.0.245.19 on macOS arm64 / CPython 3.11.18.
The host's default CommandLineTools SDK 27.2 was incompatible with AppleClang
16.0.0; this build explicitly uses the installed Xcode 15.2 SDK and macOS 11.0
deployment target without changing global developer-tool selection.

The original installed package fails both prod/debug Chrome-shape checks because
the constructor is absent. The candidate passes **46 focused tests**, including
32 new observer cases and 14 virtual performance-clock cases. Full suite:
**3744 passed, 2 skipped**. The first full run's sole failure was the superseded
assertion that PerformanceObserver must be undefined; its replacement also
asserts the truthful mark/measure profile. The final full run is green.

Coverage includes native shape/errors/options, batch ordering and entry identity,
buffered entries, single/multiple modes, drain/disconnect, callback failures,
reentrant registration, subclass/NewTarget prototype access, Page/load isolation
and disconnected callback-cycle GC. A supplementary Chrome 158 reference
preserves its observed no-IteratorClose conversion-error behavior.

The same captured ISBNdb parent/iframe scripts now construct and observe
successfully in both prod/debug. The parent proceeds into the browser-unsupported
branch; the iframe's next failure is `body.attachShadow` (missing). No full
challenge equivalence or successful iv8 verification is claimed.

Artifacts:

- `/Users/lil/Desktop/iv8-test/isbndb/reverse-records/observer-focused-tests.log`
- `/Users/lil/Desktop/iv8-test/isbndb/reverse-records/observer-full-tests.log` and XML
- `/Users/lil/Desktop/iv8-test/isbndb/reverse-records/verification-manifest.json`
- `data/isbndb-performance-observer-2026-12-02/dist/iv8-0.0.1-cp311-cp311-macosx_11_0_arm64.whl`
- Wheel SHA-256: `67b800cf3b08a10a58a655ec4a94192404aca2b234dc80ca8e02047668ad4ebd`

The wheel was initially installed into the isolated candidate directory alongside
`dist`. On 2026-12-02 at 23:35 Asia/Shanghai, the user requested installation
into `/Users/lil/miniconda3/envs/iv8-test`. The installed package matches all 17
wheel RECORD files, passes native observer/plugin smoke checks and all 46 focused
tests. The previous package and metadata were backed up before replacement;
receipt: `/Users/lil/Desktop/iv8-test/isbndb/reverse-records/installation.json`.
Existing uncommitted project
work was preserved; the task's patch is against exact pre-change copies under
`isbndb/reverse-records/source-before`, rather than against the Git base.
