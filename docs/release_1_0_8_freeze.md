# liv8 1.0.8 feature freeze and final review

The frozen runtime passed all twelve selected lanes on 2026-12-12. This version is retained as a release candidate. The stable distribution is 1.1.0.

## Source identity and review

- Commit `17d8422e46bf4942fef5389cd2b9a37b8f8327c3`, tree `3fa0d79f43d8e29333c9463a5064af5f67c4b7a7`, local tag `freeze-1.0.8`. The earlier rollback tag `v1.0.4` is unchanged.
- The review covered the changes since `ccaa4ec`, including V8 ownership, GIL and operation guards, weak identities, pending Promise handles, getter receivers, conversion boundaries and source capture. No release-blocking runtime regressions were found in the selected tests. The remaining scope and measured diagnostic costs are documented in [MON-A5](mon_a5_access_locations.md). This review did not inject native allocation failures or establish exhaustive browser equivalence.
- Three independent Python threads on each Apple Silicon ABI exercised 36 generations per ABI, including forced GC, async results, pending work during teardown, repeated disposal, BigInt conversion and cyclic History state. The four runs covered 144 generations.
- Local builds used Xcode's macOS 15.2 SDK with an 11.0 deployment target after the default SDK failed the compiler link check. The existing verified 3.11 wheel was reinstalled previously and retested from its own isolated environment. Other ABIs used fresh environments. No shared SDK or existing user installation was replaced.
- [First Windows run](https://github.com/pakeli/iv8-runtime/actions/runs/48955247588) passed the focus gate. Every ABI then reported 2 failed, 3866 passed, 4 skipped and 28 setup errors. Converting each of the five browser probes to CRLF reproduced its failing digest. Commit `b3595be69486d8868144ed0c21df85bd27dba2b7`, tree `3b4461e2784ce334a9a7c3e5b5d1329c62df3730`, fixes only the checkout attributes. Both commits have identical 207 build inputs and identical test source blobs. All five simulated Windows checkouts now match their original hashes, with 83 targeted fixture checks passing. No reference hash, assertion or test was removed.
- [Original CI](https://github.com/pakeli/iv8-runtime/actions/runs/48955089302), [original V8 CI](https://github.com/pakeli/iv8-runtime/actions/runs/48955089313), [checkout fix CI](https://github.com/pakeli/iv8-runtime/actions/runs/48955961231) and [checkout fix V8 CI](https://github.com/pakeli/iv8-runtime/actions/runs/48955961210) all passed. Each CI matrix had 16 V8-free jobs. Each Linux V8 check passed 83 move-audit cases, the 1523-case release gate and the full suite with 3898 passes and 2 skips.

## Platform results

[Linux x86-64](https://github.com/pakeli/iv8-runtime/actions/runs/48955240269) and [Windows x64](https://github.com/pakeli/iv8-runtime/actions/runs/48955962263) ran after the local macOS arm64 matrix. The release gate contains 54 modules. The selected macOS results are local. No hosted macOS wheel claim is made.

| Platform / ABI | Gate passed | Full passed / skipped | Run / artifact |
|---|---:|---:|---|
| macos cp311 | 1523 | 3898 / 2 | local cp311 |
| linux cp311 | 1523 | 3898 / 2 | 48955240269 / 16610010108 |
| windows cp311 | 1523 | 3896 / 4 | 48955962263 / 16609395896 |
| macos cp312 | 1523 | 3898 / 2 | local cp312 |
| linux cp312 | 1523 | 3898 / 2 | 48955240269 / 16610010108 |
| windows cp312 | 1523 | 3896 / 4 | 48955962263 / 16609710040 |
| macos cp313 | 1523 | 3898 / 2 | local cp313 |
| linux cp313 | 1523 | 3898 / 2 | 48955240269 / 16610010108 |
| windows cp313 | 1523 | 3896 / 4 | 48955962263 / 16609083146 |
| macos cp314 | 1523 | 3898 / 2 | local cp314 |
| linux cp314 | 1523 | 3898 / 2 | 48955240269 / 16610010108 |
| windows cp314 | 1523 | 3896 / 4 | 48955962263 / 16608359331 |

## Verified candidate wheel hashes

All twelve files passed ZIP and RECORD validation, CPU and ABI checks, source facade and license comparison, V8 marker verification and package metadata checks. Windows facade comparison accounts for the exact delvewheel 1.13.4 bootstrap and CRLF normalization. The hash-named MSVCP140 DLL and Python imports were checked. The five Actions downloads matched the GitHub artifact digests. The [verification manifest](../data/release-1.1.0-2026-12-12/1.0.8/verification.json) and per-ABI installation receipts are local under the ignored release directory.

| Wheel | SHA-256 |
|---|---|
| `liv8-1.0.8-cp311-cp311-macosx_11_0_arm64.whl` | `ac0fb6a49555f110284841123693cf3088892d5b158a68f96586f3d8fad649f8` |
| `liv8-1.0.8-cp311-cp311-manylinux_2_27_x86_64.manylinux_2_28_x86_64.whl` | `0fa13f41705c62b26d3b34deecdfc64bd0c260fd86452e7ed78272fba883f4a4` |
| `liv8-1.0.8-cp311-cp311-win_amd64.whl` | `652682a182882306281f9ca398355e33ad56ccbbee3fd03a5249d20a51354b80` |
| `liv8-1.0.8-cp312-cp312-macosx_11_0_arm64.whl` | `e568f559dd8c356028e21c4517b60c66a09a26b9d247bafad430c6fcad0dc59b` |
| `liv8-1.0.8-cp312-cp312-manylinux_2_27_x86_64.manylinux_2_28_x86_64.whl` | `eae26555a552882c3213926dc00adfdf452351348a66f007eb6d2e263b0970f2` |
| `liv8-1.0.8-cp312-cp312-win_amd64.whl` | `3c8bfa6e986e62be8911e516aab9fc64a09e23acf17103f702c226d3ea9b58d1` |
| `liv8-1.0.8-cp313-cp313-macosx_11_0_arm64.whl` | `3bc2ec4a48dae548cb78aeac9a421f67ebebdb040812ec91c297476ba02c8db2` |
| `liv8-1.0.8-cp313-cp313-manylinux_2_27_x86_64.manylinux_2_28_x86_64.whl` | `abc27abdbdc1cff603ce6fccb63ea62166e1b4f3a913bc797224e43b418af2d1` |
| `liv8-1.0.8-cp313-cp313-win_amd64.whl` | `e734b8030380af0e95879889d6b3b833d405fb6ea3e73d7eb9868453f9a51bd8` |
| `liv8-1.0.8-cp314-cp314-macosx_11_0_arm64.whl` | `aefe0de7ea137e939f3453febd7cccabc729ddde5ea42cc3ad161fa3c3c6a782` |
| `liv8-1.0.8-cp314-cp314-manylinux_2_27_x86_64.manylinux_2_28_x86_64.whl` | `38b189cc8e3fc9b4a85517ce0f00d8f562852d456c7fe1d9f263218b96baf6e5` |
| `liv8-1.0.8-cp314-cp314-win_amd64.whl` | `4e971639aec2dc14a183f7af3e005addb921e7bae0c30d5cc103f2a3fb581cd2` |
