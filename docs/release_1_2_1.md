# liv8 1.2.1 release verification

On 2026-12-13 all twelve V8-linked wheels passed the release checks. See
[downloads](https://github.com/pakeli/iv8-runtime/releases/tag/v1.2.1), [release notes](release_notes_v1.2.1.md) and
[scope](runtime_1_2_0.md#121-release-scope).

## Build source

[PR #37](https://github.com/pakeli/iv8-runtime/pull/37) builds from [commit `64a061ac2258da0d443558b2e855d8ca0bad5ed3`](https://github.com/pakeli/iv8-runtime/commit/64a061ac2258da0d443558b2e855d8ca0bad5ed3),
tree `829acfd1d34ad327a78bb6885aaf789a8a05d557`. The follow-up commit records verification in documentation only.
The local [source manifest](../data/release-1.2.1-2026-12-13/1.2.1/source-manifest.json) identifies all 210 build
inputs and 578 files including tests, workflows and tools. Compared with
the [1.2.0 local build](runtime_1_2_0_report.md), only the package version and
four native files changed among the build inputs. The native changes preserve
Page setup errors when V8 supplied no exception. V8 remains 15.0.245.19.

## Installed-wheel tests

Standard CPython 3.11–3.14. Each release lane runs the same 58 test modules
before the complete suite. The two V8-free tests are skipped on linked builds.
Windows has two additional platform-specific skips.

| Platform / ABI | Gate passed | Full passed / skipped | Run / artifact |
|---|---:|---:|---|
| macos cp311 | 1583 | 3958 / 2 | local cp311 |
| linux cp311 | 1583 | 3958 / 2 | 49079193648 / 16662117053 |
| windows cp311 | 1583 | 3956 / 4 | 49079199245 / 16661651931 |
| macos cp312 | 1583 | 3958 / 2 | local cp312 |
| linux cp312 | 1583 | 3958 / 2 | 49079193648 / 16662117053 |
| windows cp312 | 1583 | 3956 / 4 | 49079199245 / 16661413724 |
| macos cp313 | 1583 | 3958 / 2 | local cp313 |
| linux cp313 | 1583 | 3958 / 2 | 49079193648 / 16662117053 |
| windows cp313 | 1583 | 3956 / 4 | 49079199245 / 16661194505 |
| macos cp314 | 1583 | 3958 / 2 | local cp314 |
| linux cp314 | 1583 | 3958 / 2 | 49079193648 / 16662117053 |
| windows cp314 | 1583 | 3956 / 4 | 49079199245 / 16661388831 |

- Local Apple Silicon builds used CPython 3.11.18, 3.12.4, 3.13.16 and 3.14.8, the macOS 15.2 SDK and deployment target 11.0. The 3.11 wheel passed all four installation tests first, including the unchanged regression from 1.2.0. Each fresh venv passed pip check, package and V8 version checks and a three-thread smoke test covering 36 Page generations.
- After local verification, the Linux x86-64 [49079193648](https://github.com/pakeli/iv8-runtime/actions/runs/49079193648) and Windows x64 [49079199245](https://github.com/pakeli/iv8-runtime/actions/runs/49079199245) workflows built and tested the remaining eight wheels. The release tag is excluded from automatic wheel publication to preserve the audited files.
- Push checks [49078970206](https://github.com/pakeli/iv8-runtime/actions/runs/49078970206) and PR checks [49079006420](https://github.com/pakeli/iv8-runtime/actions/runs/49079006420) each passed all 16 V8-free jobs. Both Linux Python 3.13 V8 checks, [49078970155](https://github.com/pakeli/iv8-runtime/actions/runs/49078970155) and [49079006369](https://github.com/pakeli/iv8-runtime/actions/runs/49079006369), passed the move audit, release gate and full suite.

## Independent local comparison

The [CPython 3.11 checks](../data/release-1.2.1-2026-12-13/1.2.1/independent/report.json) reproduced the lost
message on 1.2.0. On 1.2.1 the Python RuntimeError includes the stage and a
throwing getter keeps its original JS details. Ordinary prod results and 593
debug lines matched 1.1.0, including isolation checks across four threads.

For 100,000 Navigator language reads in a single debug batch, median peak RSS
across three fresh processes per version measured 392.9 MiB on 1.1.0 and
103.4 MiB on 1.2.1. The latter kept 16,384 records and reported 83,616 dropped
operations. The measurement is specific to this workload. Debug capture
budgets do not bound process memory. The tests do not simulate every possible
internal V8 allocation failure.

## Artifact integrity

The five Actions ZIPs matched their reported digest, size and source commit.
Each wheel passed CRC, RECORD, distribution metadata, ABI, native architecture,
Python source and license checks. Windows checks include the repaired DLLs and
imports. Offline pip selection matched the expected wheel and SHA-256 in all
twelve combinations. No user environment was replaced. Local evidence includes
the [verification manifest](../data/release-1.2.1-2026-12-13/1.2.1/verification.json) and per-ABI installation
receipts under `macos/cp31*/pip-install.json`. The release includes `SHA256SUMS`.

| Wheel | SHA-256 |
|---|---|
| `liv8-1.2.1-cp311-cp311-macosx_11_0_arm64.whl` | `aedcc9212af2da0b076477fcda76ca0b69b293dfa61db0e866f4314c250e9c56` |
| `liv8-1.2.1-cp311-cp311-manylinux_2_27_x86_64.manylinux_2_28_x86_64.whl` | `4324a50434357d9fbf8e138a394667a0f14194b6747dcc6e67e1fa84efe7a0d5` |
| `liv8-1.2.1-cp311-cp311-win_amd64.whl` | `167298f6d852cb08fd18c3c675073d784a36dcc477592f654fc8d3621d9328c2` |
| `liv8-1.2.1-cp312-cp312-macosx_11_0_arm64.whl` | `5e891a5c4a60d1e0a58571d53bb38bd4f122204366bb7f5adbc1115143ee2ddb` |
| `liv8-1.2.1-cp312-cp312-manylinux_2_27_x86_64.manylinux_2_28_x86_64.whl` | `0ad43f2929cb41649f70bf614f4f5eaa5aaf3484d28e5a6597e39e1426f53150` |
| `liv8-1.2.1-cp312-cp312-win_amd64.whl` | `4ebdddd9e70288137bd1a021f43ae609b24f8f433899e4d19315e9531c09e9ae` |
| `liv8-1.2.1-cp313-cp313-macosx_11_0_arm64.whl` | `40b622729aceaba0c55364c3ec78902962511eee44e2682945c07900594c0a3a` |
| `liv8-1.2.1-cp313-cp313-manylinux_2_27_x86_64.manylinux_2_28_x86_64.whl` | `9be93f1e2eb2d5994ac1a99c9096cea8f7e8c490c6165967a21f078b50dccaaf` |
| `liv8-1.2.1-cp313-cp313-win_amd64.whl` | `c721fab5739897cbc9281f2ad13dbd1375fdaf40c58a93c93c9085e6399bb392` |
| `liv8-1.2.1-cp314-cp314-macosx_11_0_arm64.whl` | `ea12512d74695665aba83c52bf40d66c0aee6f0116687b50031bc4d7a5c7fb06` |
| `liv8-1.2.1-cp314-cp314-manylinux_2_27_x86_64.manylinux_2_28_x86_64.whl` | `0e19372f17ff38b94e52d72c8024131c22f25426cd562720f5914c9546b3580e` |
| `liv8-1.2.1-cp314-cp314-win_amd64.whl` | `e7038c6bfe9a9950d102631552e9f987be2c217f1018442ab785b516eb0c06ef` |
