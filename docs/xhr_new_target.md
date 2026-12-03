# XHR construction reads NewTarget.prototype once

Date: `2026-11-29`

Status: **Implemented and locally verified on macOS arm64 / Python 3.11;
cross-platform release verification pending.**

The user requests fixing XMLHttpRequest construction when `newTarget.prototype`
has observable behavior. V8 already reads that property when allocating the
constructor receiver. The current XHR path then performs another JS property
read, which can run a Proxy trap twice, select a different prototype, or throw an
exception from a second read that a browser does not perform.

The fix reuses the prototype V8 selected for the constructor receiver, following
the existing path used by other approved native interfaces. Limit the change to
XMLHttpRequest. Preserve ordinary construction, subclassing, native receiver
branding, initial fields, Upload identity and the established request-method
placeholders. No request transport or XHR state-machine behavior is added.

Browser reference and offline regression cases must cover changing prototype
results, an exception only on a second read, a first-read exception, non-object
prototype values and custom prototype objects. Run the same cases with logging
enabled and disabled, including after reload. Build and validate macOS arm64 /
Python 3.11 first; cross-platform release verification remains separate.

## Browser comparison and regression

`test/fixtures/xml_http_request/new_target_probe.js` and
`chrome_new_target.json` record nine cases from Chrome **158.0.8127.88** in a fresh
headless profile on a local `data:` document. The capture disables background
networking and external DNS and performs no XHR transport. Capture UTC time,
browser/OS, flags and probe SHA-256 are recorded in the fixture; local capture
date is `2026-11-29` in Asia/Shanghai.

Chrome reads the property once and uses the first object returned. An exception
only on a second read never occurs; a first-read exception keeps its identity.
Null, undefined and number values select `Object.prototype`. A selected custom
prototype, including an object with a null prototype, still retains the internal
XHR receiver brand and stable Upload identity. The prior implementation read
twice and incorrectly kept `XMLHttpRequest.prototype` for non-object values.

The repair adds only XMLHttpRequest to the existing constructor-receiver
prototype reuse branch in `src/core/web_interface.cpp`. The new offline test
module checks the browser results in prod/debug, before load and after one/two
loads, plus getter side effects, constructor-log counts, first-error handling and
the unchanged inert open/header/send methods. The old cp311 wheel fails **10** of
the **12** new tests; the repaired wheel passes **12/12**. The existing XHR and
Web IDL tests pass **183/183**. Full installed-wheel suite: **3661 passed,
2 skipped**, with no exclusions. An independent final review found no blocker.

## Build evidence

The working-tree candidate is based on `c1a2ec8` and includes the previously
validated API-value log formatting change. V8 remains pinned to 15.0.245.19; its
monolith is reused and the native extension rebuilt for Python 3.11.18 / macOS
arm64. Logs, XML reports, captured browser output and exact hashes for **526**
source/reference paths are under `data/xhr-newtarget-cp311-2026-11-29/`.

Wheel: `iv8-0.0.1-cp311-cp311-macosx_11_0_arm64.whl`.
SHA-256: `b29ea83b7356dde3c8399e9d23dddb3cf84a598166ce4756e7a8b51b255e1eae`.
Wheel RECORD, all eight Python facade files, bundled licenses, native arm64 ABI
and macOS 11.0 minimum were verified in an isolated installation. No shared SDK
replacement or remote release verification is claimed.
