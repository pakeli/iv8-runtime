# liv8 1.1.0 release verification

On 2026-12-12 all 12 selected V8-linked release lanes passed on the same 1.1.0 build source. The [release page](https://github.com/pakeli/iv8-runtime/releases/tag/v1.1.0) distributes the audited wheels and `SHA256SUMS`. See [release notes](release_notes_v1.1.0.md) for installation and scope.

## Source and review

- [Build commit](https://github.com/pakeli/iv8-runtime/commit/d1470923e5ecca4beae6d43d7459ebca89341483) `d1470923e5ecca4beae6d43d7459ebca89341483`, tree `7baf5da605e071c64e8a8a7b15e2db55891a17db`. Built from the clean release branch for [PR #36](https://github.com/pakeli/iv8-runtime/pull/36). The subsequent release evidence commit changes documentation only. The release tag targets the protected master merge with identical runtime, test and workflow bytes.
- The [1.0.8 candidate](release_1_0_8_freeze.md) passed the same 12 lanes. Comparing its 207 inputs with the stable build shows a single changed build input, `pyproject.toml`. The changes are the version, summary and stable classifier. All Python and C++ runtime sources, headers, CMake inputs, tests and build tools remain identical to the frozen commit. Checkout rules preserve the hashed LF bytes for five probes on Windows.
- The V8 monolith stays pinned to 15.0.245.19 at `209c9cea0db17d8caf23e9d2c7de08c351609744`. The SHA-only TF-PSA-Crypto 1.1.2 archive was checked against `799764c15cebd0d8cc161c71f9601009b2992f471828739fb4d72573b87f8298`. Matching V8 builds were reused. The extension was rebuilt on all twelve lanes.
- Final review checked isolate lifetime, GIL boundaries, debug metadata, weak references, receiver validation and release packaging. The release retains the documented offline profile and the [MON-A5 limits](mon_a5_access_locations.md). Native allocation failure paths, including existing checked-local assertions during bootstrap, were not fault-injected. This is a functional and packaging verification, without a claim of full browser compatibility.
- Each macOS interpreter ran three independent threaded pages across 36 generations. Forced GC, pending tasks at teardown, trace cleanup, clone identity, exception capture, conversion and repeated disposal passed. The timing comparison below is specific to this machine.

## Acceptance results

The 54-module gate runs before the full offline suite in each installed environment. The supported targets are standard CPython 3.11–3.14, Apple Silicon macOS 11+, Windows x64 and manylinux x86-64. A slash separates full-suite passes from skips. Windows has two additional platform-specific skips.

| Platform / ABI | Gate passed | Full passed / skipped | Run / artifact |
|---|---:|---:|---|
| macos cp311 | 1523 | 3898 / 2 | local cp311 |
| linux cp311 | 1523 | 3898 / 2 | 48957827644 / 16610364070 |
| windows cp311 | 1523 | 3896 / 4 | 48957833305 / 16609278056 |
| macos cp312 | 1523 | 3898 / 2 | local cp312 |
| linux cp312 | 1523 | 3898 / 2 | 48957827644 / 16610364070 |
| windows cp312 | 1523 | 3896 / 4 | 48957833305 / 16609474499 |
| macos cp313 | 1523 | 3898 / 2 | local cp313 |
| linux cp313 | 1523 | 3898 / 2 | 48957827644 / 16610364070 |
| windows cp313 | 1523 | 3896 / 4 | 48957833305 / 16609847448 |
| macos cp314 | 1523 | 3898 / 2 | local cp314 |
| linux cp314 | 1523 | 3898 / 2 | 48957827644 / 16610364070 |
| windows cp314 | 1523 | 3896 / 4 | 48957833305 / 16610446171 |

- macOS arm64 used local CPython 3.11.18, 3.12.4, 3.13.16 and 3.14.8, with 3.12–3.14 running concurrently after 3.11 passed. All four used the Xcode macOS 15.2 SDK with deployment target 11.0. macOS release wheels are verified locally, independently of the V8-free hosted Mac jobs.
- [Linux release](https://github.com/pakeli/iv8-runtime/actions/runs/48957827644) and [Windows release](https://github.com/pakeli/iv8-runtime/actions/runs/48957833305) ran via workflow dispatch after the macOS matrix. The 1.1.0 tag intentionally does not launch another build that could overwrite these verified binaries. All gate and full-suite steps remain enabled.
- The fixed source passed [16 V8-free jobs](https://github.com/pakeli/iv8-runtime/actions/runs/48957611693) and the [Linux Python 3.13 V8 check](https://github.com/pakeli/iv8-runtime/actions/runs/48957611695), including 83 move-audit tests, 1523 gate tests and the full 3898 passes with 2 skips. The corresponding [PR build](https://github.com/pakeli/iv8-runtime/actions/runs/48957696880) and [PR V8 check](https://github.com/pakeli/iv8-runtime/actions/runs/48957696900) also passed.

## Artifact integrity

The five GitHub Actions ZIPs were checked against their API digest and size before verifying all 12 package inventories, wheel CRCs, SHA-256 RECORD entries, metadata, tags, V8 marker, facade sources, licenses and native architecture. Windows validation checked the exact delvewheel 1.13.4 bootstrap, PE imports, Python DLL version and hash-mangled MSVCP140 DLL. All 12 pip interpreter/platform selections chose the expected wheel and digest. Each macOS wheel was installed in a fresh, isolated environment with 14 files checked byte for byte. Existing user installations and historical wheels were preserved.

| Wheel | SHA-256 |
|---|---|
| `liv8-1.1.0-cp311-cp311-macosx_11_0_arm64.whl` | `5076bf20b13b58326a992dc2b782c8e84bbbc5affbc6bffa381460f5ef56f314` |
| `liv8-1.1.0-cp311-cp311-manylinux_2_27_x86_64.manylinux_2_28_x86_64.whl` | `1a40b8866e0e9101404090746d4a40364c6e336e8c3a9a7932313b25fee63227` |
| `liv8-1.1.0-cp311-cp311-win_amd64.whl` | `ebf0f3638ac27d9bf5b43f3cceb44ac8e956936390456fbcba7e2d75507cbf9a` |
| `liv8-1.1.0-cp312-cp312-macosx_11_0_arm64.whl` | `5373f9cffe77082409fc811c2d1e104db9f4afb37f02962c4811d46de71ac601` |
| `liv8-1.1.0-cp312-cp312-manylinux_2_27_x86_64.manylinux_2_28_x86_64.whl` | `77f409d90ccb7d1c3150f1c5c0b66f2fdcde33925a3422373865ac84de5e3361` |
| `liv8-1.1.0-cp312-cp312-win_amd64.whl` | `4105317c279b1b7e156dfe70bbf24112c26bb154c91a46a19cafc91e685eff12` |
| `liv8-1.1.0-cp313-cp313-macosx_11_0_arm64.whl` | `17510228273957b2286d9350f58c8bdf3d9a6f9b473108e44ac9eefd85bb7bd5` |
| `liv8-1.1.0-cp313-cp313-manylinux_2_27_x86_64.manylinux_2_28_x86_64.whl` | `9792755a1156adae66c0d6cc0acfe3c3a8030aacac0ba9e6345226932590f2b0` |
| `liv8-1.1.0-cp313-cp313-win_amd64.whl` | `520b380f683f7c11f147790fbf71e73b06298d16b0af9b8474f201e42361fc40` |
| `liv8-1.1.0-cp314-cp314-macosx_11_0_arm64.whl` | `0e717a01308728f58473b11aa23d120ce527b1b7935c1f9fa17b6fed3bb19939` |
| `liv8-1.1.0-cp314-cp314-manylinux_2_27_x86_64.manylinux_2_28_x86_64.whl` | `a29dadb88264ef890d97c21a64680352bd37f826449c3477906c9d195ad30ec4` |
| `liv8-1.1.0-cp314-cp314-win_amd64.whl` | `f830627bddac1266418988b5592c4e9bde877cbe28c07a94d95280263890145d` |

## Local comparison and receipts

Repeated reads of a cached Navigator were measured on macOS arm64 CPython 3.11 in fresh processes with stdout redirected to the null device. Medians cover 10,000 operations, two warmups and seven measured runs per case. Debug timing includes capture, conversion and formatting.

| Workload | 1.0.8 median ms | 1.1.0 median ms |
|---|---:|---:|
| prod, language | 1.977 | 1.919 |
| prod, missing key | 0.369 | 0.346 |
| debug, language | 48.516 | 48.707 |
| debug, missing key | 32.976 | 33.009 |

These medians are workload-specific and do not establish a general speed change. The local evidence root is `data/release-1.1.0-2026-12-12/1.1.0`. It contains the source manifest, per-job logs, artifact ZIPs, macOS per-ABI installation receipts, the wheel audit, pip selection report, benchmark samples and verification manifest. As with prior milestones, generated artifacts stay under ignored `data/` and are excluded from Git.
