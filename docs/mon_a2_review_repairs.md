# MON-A2 review repairs in liv8 1.0.3 and 1.0.4

On 2026-12-12, the 1.0.4 working tree passed local macOS arm64 verification on CPython 3.11.18 with V8 15.0.245.19. Cross-platform release lanes remain pending. The [original MON-A2 record](mon_a2_returned_structure_tracing.md) describes the 1.0.2 implementation. These repairs kept the same public API. The local tag `v1.0.4` now preserves this baseline for [MON-A3](mon_a3_protocols_and_attempts.md).

## Behavior

- History in debug now snapshots enumerable own string keys in order. One identity map spans objects, sparse arrays, Map keys and values, Set entries, views and error causes. Getters run on the public receiver and can delete a later key. Unsupported values stop the walk before subsequent getters. A failed operation leaves the existing state, URL and length unchanged.
- Debug History uses the pinned V8 serializer's host-object callback to distinguish ordinary records from unsupported exotic values without an exploratory property read. V8 snapshots native leaves, including resizable buffers. A private buffer ID binds a view to its already copied buffer. The original buffer stays attached. The final state still uses the History serializer, and production still sends the input directly to it.
- The 1.0.3 implementation reused the structured clone depth limit and missed error causes and buffer metadata. In 1.0.4 a work stack traverses containers in depth-first order. The existing structured clone limit remains 512. Debug History caps preparation at 8192 levels to bound endlessly expanding getter chains. V8 may reject shallower states during serialization. No transfer-list API or history traversal was added.
- Structured clone creates own data properties, skips symbols and never invokes a setter on the destination prototype. Reads in structured clone, postMessage, performance detail, Python conversion and the vibration array overload preserve the original getter receiver. Only internal returned-structure proxies receive this treatment.
- The debug hasOwnProperty observer receives the original unboxed receiver through an apply trap, including null and undefined. The existing native source observer recognizes the exact installed wrapper. Vibration selects the real array path and rechecks length after each element.
- Each temporary structure's identity is tied to its proxy handler via a weak V8 handle. Collection erases its access-trace ID. Draining logs does not invalidate live object IDs. The lifecycle count is exposed only on the private native test interface.
- JS-to-Python scalar, container and retained-value conversion now preserves unpaired UTF-16 surrogates and leading BOMs. Exact finite integral Numbers produce Python integers beyond int64, while negative zero remains a float. V8 BigInt words are converted without decimal parsing or changing Python's digit limit. These outcomes follow the [M1 contract](api_contract.md).

## Offline evidence

[Chrome fixture](../test/fixtures/mon_a2_parity.json) and [probe](../test/fixtures/mon_a2_parity.js) were captured in Google Chrome 158.0.8127.109 on macOS arm64, headless with a temporary profile, local file URL, extensions disabled and no user activation. Pytest checks the probe hash and uses the recorded results without launching a browser. Both [Page tests](../test/test_mon_a2_parity.py) and [conversion tests](../test/test_conversion_boundaries.py) are included in all three release focus lists.

The initial 1.0.2 comparison failed 10 of 19 Page cases and all six M1 cases. Version 1.0.3 passed those cases and the new GC test. Eight further History checks exposed three debug failures on 1.0.3. All 34 added tests pass on 1.0.4. Replaying the 13 original script examples in both modes and four M1 examples also passed.

| Local CPython 3.11 lane | 1.0.3 | 1.0.4 |
|---|---|---|
| Added tests at build time | 26 passed | 34 passed |
| Focused, 19 modules | 501 passed, 1 skipped | 509 passed, 1 skipped |
| Move audit | 83 passed | 83 passed |
| Full offline suite | 3785 passed, 2 skipped | 3793 passed, 2 skipped |

The two full-suite skips are V8-free skeleton checks. The 1.0.4 [long GC run](../data/review-repair-1.0.4-2026-12-12/gc-long.log) performed 1,200,000 reads in batches of 500 with one debug page. All 12 checks after forced GC reported zero live temporary structures. The short GC test also holds one reference across drains, checks its ID and releases it. Process RSS includes V8 and allocator caches and is not a live-object count.

## Build and installation receipts

Both wheels use base commit `595171d072cc91b52b0a2043b9a705b74d4772ce`, base tree `21948ba47037c3e57bc6d2963a2837e5f95266a7`, plus the 34 modified inputs recorded against HEAD in each 205-input manifest. The two source sets differ in pyproject.toml, structured_clone.cpp and history_state.cpp/h. The initial 1.0.4 compile stopped at an unsupported Context accessor before linking or producing a wheel. The completed build passes the isolate explicitly.

Each version was installed into a fresh sibling `venv` in its own artifact directory. No existing installation was overwritten. Wheel metadata, installed version, V8 version and all 14 packaged files were checked. Receipts and binaries are local under ignored `data/`. No hosted CI runs or published artifacts were created.

- `liv8-1.0.4-cp311-cp311-macosx_11_0_arm64.whl` (11,682,925 bytes), SHA-256 `39ac6aa7a4507c189adeed3c375ec1bf957cff64023ea4391a24e0ca7bd09e0d`. [Source](../data/review-repair-1.0.4-2026-12-12/source-manifest.json), [patch](../data/review-repair-1.0.4-2026-12-12/build-inputs.patch), [installation](../data/review-repair-1.0.4-2026-12-12/installation.json), [verification](../data/review-repair-1.0.4-2026-12-12/verification-manifest.json), [full log](../data/review-repair-1.0.4-2026-12-12/full-isolated.log).
- `liv8-1.0.3-cp311-cp311-macosx_11_0_arm64.whl` (11,681,837 bytes), SHA-256 `a6d30b4ac02ab4480f1c4c1d51a9fa655dcbd12457b4aa781e1588608aaa9cf6`. [Source](../data/review-repair-2026-12-12/source-manifest.json), [patch](../data/review-repair-2026-12-12/build-inputs.patch), [installation](../data/review-repair-2026-12-12/installation.json), [verification](../data/review-repair-2026-12-12/verification-manifest.json), [additional cases](../data/review-repair-1.0.4-2026-12-12/before-history.log).
