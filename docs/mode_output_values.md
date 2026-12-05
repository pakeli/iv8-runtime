# Mode logs show executed APIs and iv8 results

Date: `2026-11-28`

Status: **Implemented and locally verified on macOS arm64 / Python 3.11;
cross-platform release verification pending.**

The user requests simple execution logs: record the APIs that webpage JavaScript
accesses or calls, and show the values supplied by the current iv8 environment.
Missing-API diagnosis and missing-versus-unsupported classification are removed
from the planned work.

`Page(mode="debug")` continues to emit completed batches after load, eval and
event-loop pumps. Existing properties and methods keep their current values and
behavior. An absent property read returns JavaScript `undefined`, so its GET log
also prints `undefined` instead of the former `<missing>` marker. Reading a known
native method prints `<Function>`; invoking it retains the normal CALL log with
arguments and its captured return value. Existing native host-type labels remain.

This changes text output, not execution. Exceptions remain real exceptions;
logging does not fabricate implementations, turn failed calls into `undefined`,
inspect object contents, execute getters or await returned Promises. Uncaptured
results remain explicitly unrecorded rather than being presented as `undefined`.
Internal event metadata is preserved for existing instrumentation and tooling.
No new public controls, reports or diagnostic classification are introduced.

Example:

```text
GET navigator.language -> "en-US"
GET navigator.notThere -> undefined
METHOD document.querySelector -> <Function>
CALL document.querySelector("#absent") -> null
```

The constructor-only mode contract remains in `page_constructor_mode.md`.
Build and verify the macOS arm64 / Python 3.11 wheel first.

## Local verification

The constructor-mode changes were committed first as `c1a2ec8`. This subsequent
working-tree output change passes **272 focused tests** and the full installed
Python 3.11.18 wheel suite: **3649 passed, 2 skipped**. Actual debug output verifies
existing property values, absent reads as `undefined`, function references and
method return values. Calling an absent method still raises JavaScript TypeError;
unrecorded results are not invented. Existing getter/Proxy safety tests remain
green. The native binary is unchanged.

Artifacts, logs, test XML, the 523 source/deletion hashes and verification manifest
are under `data/api-values-cp311-2026-11-28/`. The wheel is
`iv8-0.0.1-cp311-cp311-macosx_11_0_arm64.whl`, SHA-256
`f15f0b33fff05659f615f1e8e047cd8bc7740e5ffe740183df4d300eb962f92a`.
RECORD hashes, all eight packaged Python files and bundled licenses were checked;
the native hash matches the previously verified arm64/macOS 11.0 binary. This
records local build acceptance, not remote release verification or SDK deployment.
