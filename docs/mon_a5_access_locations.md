# MON-A5 access locations and selective stacks

On 2026-12-12, `liv8 1.0.8` passed local macOS arm64 verification with CPython 3.11.18 and V8 15.0.245.19. The [1.0.8 freeze report](release_1_0_8_freeze.md) and [1.1.0 stable report](release_1_1_0.md) record the subsequent successful release matrices. MON-A1 through MON-A5 now have local implementations and validation. The prior `codex/mon-a4` branch and local rollback tag `v1.0.4` remain available.

## Output contract

The existing constructor modes remain unchanged. `Page(mode="debug")` prefixes each observed operation with `[script:line:column]`. Ordinary operations keep a single line. A missing script name, unavailable frame or unusable position gives `[unknown]`. Bare `JSContext` and production pages do not capture these frames. The monitor uses V8 metadata without script rewriting, user stack formatters or an Inspector session.

```python
import liv8

with liv8.Page(mode="debug") as page:
    page.eval(
        "function read() { return navigator.missing; }\nfor(let i=0;i<2;++i) read();",
        name="main.js",
    )
```

The [recorded output](../data/mon-a5-2026-12-12/examples.log) keeps both accesses while displaying the repeated stack once.

```text
[main.js:1:19] GET window.navigator -> <Navigator>
[main.js:1:36] GET navigator.missing -> undefined
    at read (main.js:1:36)
    at <anonymous> (main.js:2:22)
[main.js:1:19] GET window.navigator -> <Navigator>
[main.js:1:36] GET navigator.missing -> undefined
```

| Operation | Source prefix | Extra frames |
|---|---|---|
| Ordinary reads, writes, method references, calls, successful or unsuccessful existence checks, descriptors, enumeration | Direct user site | None |
| A confirmed missing property, array index or symbol | Direct user site | Up to five |
| Read-only write attempt, rejected write, illegal receiver or synchronous failure of a traced operation | User site issuing the operation | Up to five |
| Fulfilled host Promise | Original call or getter | None |
| Rejected host Promise | Original call or getter | V8 error frames when available, otherwise the retained issuing chain when available |
| Callback error or unmatched unhandled rejection | Throw site, error origin or observed rejection location when available | Available user frames |

`undefined` alone does not imply absence. For returned structures the observer checks real properties before the read. It stops at an unknown Proxy or interceptor, without invoking a getter or probing a Proxy trap a second time. The diagnostic examines up to 128 objects on a prototype chain. A returned value, a user getter returning `undefined`, a false `HAS`, or a missing descriptor does not by itself expand a stack.

## Implementation and limits

- Source positions use one-based lines and UTF-16 columns from V8. The private `location` frame includes script ID, script name or sourceURL, function name, line and column. The execution batch's `resource_name` and `source_kind` keep their original meaning, even when a function comes from a different file. Older archived reports without location fields retain their old formatting. The existing raw exception metadata and `JSError` coordinate conventions do not change.
- Normal operations request one frame. Missing reads and known attempts request five. A failed completion can collect its caller before the native callback returns. A folded method call uses the invocation site. If an internal frame occupies a slot, the bounded search examines up to 32 frames, dropping registered runtime script IDs and engine frames. Unnamed eval or Function code does not inherit a parent's filename.
- The per-batch cache holds up to 4096 user sites keyed by script ID and V8 source position. Additional sites are still captured. Events share copied native frame data, and the Python batch reuses frame dictionaries. This metadata carries no live V8 handles. Events in the same generation with the same displayed chain share one stack display per output batch. The comparison includes every displayed frame's script ID, name, line, column and function. Recursion inside one stack is preserved. The next batch starts a new display set.
- Promise observations can outlive a drain. The original API location travels with the MON-A4 observation. A Promise rejection can point into a different file from its call. The existing pending-handle limits and collection behavior still apply. No scheduling-parent reconstruction or source-map translation is attempted. The prefix describes the loaded script, which may be minified. A plain JS exception outside monitored operations still follows the existing exception channel.
- Parsers that relied on a verb at the first character must account for the prefix and indented frame lines. Control characters and closing brackets in source labels are escaped. Source labels can include full URLs supplied by the caller.

## Browser comparison and checks

The [calibration page](../test/fixtures/mon_a5/reference.html) ran in Google Chrome 158.0.8127.109, headless on macOS arm64 with an isolated temporary profile, local files and extensions disabled. Only the calibration page uses synthetic getters and an Error stack to collect reference locations. The [same external script](../test/fixtures/mon_a5/probe.js) ran against the native liv8 Navigator with no injected getters. The [fixture](../test/fixtures/mon_a5/chrome.json) records both input hashes and the execution conditions. Chrome and liv8 agreed at line 2, columns 42, 63 and 84 after a supplementary-plane character, and on the two caller frames for the missing key.

| Local check | Result |
|---|---|
| [MON-A5 tests](../test/test_mon_a5_access_locations.py) | 25 passed |
| Focused regression suite, 64 modules | 1630 passed, 1 skipped |
| Move audit | 83 passed |
| Full offline suite | 3898 passed, 2 skipped |

Both full-suite skips target V8-free skeleton builds. Initial focus checks flagged 42 assertions assuming the old line format. Updated tests check the new coordinates or validate the prefix before comparing the original operation payload. The inline script fixture uses the existing inline-only numbering. The same wheel was used for all checks.

An [isolation check](../data/mon-a5-2026-12-12/isolation.log) ran three independent debug pages on three threads across 30 page generations. Each generation exercised 4200 distinct sites, exceeding the cache limit. All 126,000 GET positions and 30 Promise results after GC matched their expected sources with no dropped events.

## Local cost

Each row uses one fresh process per version, two warm-ups followed by seven timed evaluations of 10,000 reads at a repeated site. Debug timings include native capture, Python conversion and formatting with stdout redirected to the null device. Values below are medians in milliseconds and process peak RSS in MiB. The [benchmark script](../data/mon-a5-2026-12-12/compare.py) and [raw samples](../data/mon-a5-2026-12-12/bench.jsonl) are local.

| Mode and operation | 1.0.7 ms | 1.0.8 ms | 1.0.7 peak MiB | 1.0.8 peak MiB |
|---|---:|---:|---:|---:|
| prod, language | 2.016 | 2.041 | 50.0 | 50.0 |
| prod, missing key | 0.399 | 0.351 | 49.4 | 49.4 |
| debug, language | 42.956 | 49.632 | 123.9 | 135.5 |
| debug, missing key | 21.011 | 32.071 | 104.2 | 131.9 |

The extra debug time in these samples was 6.676 ms for ordinary reads and 11.060 ms for missing reads. Stack folding saves output lines. It still requires a stack comparison for each qualifying operation. RSS includes V8, Python and allocator caches. Measurements on this workload do not establish timing guarantees on other platforms or web scripts.

## Build evidence

The [source manifest](../data/mon-a5-2026-12-12/source-manifest.json) and [patch](../data/mon-a5-2026-12-12/build-inputs.patch) bind the 207 build inputs to base commit `9ce7b954c814b8199fee1e64d664a9e0fe893962`, tree `9f869cfdb637b14c5cf3dfa830530995068c5df3`, plus ten changes including `src/core/access_location.cpp`.

- [liv8-1.0.8-cp311-cp311-macosx_11_0_arm64.whl](../data/mon-a5-2026-12-12/dist/liv8-1.0.8-cp311-cp311-macosx_11_0_arm64.whl), 11,709,241 bytes, SHA-256 `ac0fb6a49555f110284841123693cf3088892d5b158a68f96586f3d8fad649f8`.
- The [installation receipt](../data/mon-a5-2026-12-12/installation.json) records the fresh environment at `data/mon-a5-2026-12-12/venv`. The wheel metadata and installed package version match 1.0.8. All 14 packaged files were verified byte for byte. No existing environment was overwritten or required a backup.
- [Verification manifest](../data/mon-a5-2026-12-12/verification-manifest.json) and [full test log](../data/mon-a5-2026-12-12/full-isolated.log). The new module is in all three release focus lists. Artifacts are under ignored `data/` and no hosted CI run or publication was started.
