# Install toString monitoring only in debug mode

Date: `2026-11-29`

Status: **Implemented and locally verified on macOS arm64 / Python 3.11;
cross-platform release verification pending.**

The user chooses to install the Function.prototype.toString and
Object.prototype.toString monitoring Proxies only in debug mode. Default
`Page()` and explicit `Page(mode="prod")` preserve the original V8 builtin
functions through construction and every load. Inspector must report those two
entries as functions without Proxy subtype/target/handler metadata.

`Page(mode="debug")` installs the observers before any user script, including
eval/pumps before the first load. Every fresh debug generation installs once;
subsequent logging resets reuse the installation marker and do not overwrite
user replacements. Return values, exceptions, argument/receiver capture and
existing automatic output remain unchanged. Debug entries are still Inspector-
visible Proxies; this user-selected solution does not promise transparency there.

Mode is fixed through the public constructor. Disabling the private capture path
in instrumentation tests need not uninstall an existing debug observer. Aliases
captured in a prod generation before a private enable remain original functions
and are not retroactively monitored. Tests that observe cached debug aliases
must create a debug Page before caching them.

This changes Page host initialization only. It requires no V8 source patch or
new public API and does not change Python JSValue printing. Validate native
Inspector types, JS return/shape parity, debug output, user overrides, reload and
Page isolation on the priority macOS arm64 / Python 3.11 wheel.

## Implementation and verification

Page initialization no longer installs these observers unconditionally.
Private debug enable installs them before starting capture; debug reloads install
them before returning the new generation to the caller. Both paths propagate
installation failures under the context operation guard, with V8 work performed
without the Python GIL. The per-generation marker preserves idempotence and user
overrides. The original toString algorithms and Proxy trap implementation are
unchanged.

The 12 new mode tests fail **8/12** on the prior wheel and pass after this change.
Five focused modules pass **154 tests**; the full installed-wheel suite passes
**3673 tests, 2 skipped**, with no exclusions. Existing toString/tag fixtures now
cache aliases after debug construction; the explicit query-before-enable case
continues to start in prod and preserves its original assertions.

Direct in-process Inspector probes use no HTTP server or sockets. Default/prod
report `type=function`, no subtype, and only ordinary `[[Prototype]]`/`[[Scopes]]`
internals for these entries, matching the Chrome 158.0.8127.88 comparison captured
in `data/tostring-compare-2026-11-29/chrome-inspector.json`. Debug reports
`subtype=proxy` and `[[Target]]`/`[[Handler]]`/`[[IsRevoked]]`. All three states were
checked before load and after two loads. Existing offline browser fixtures also
protect function shape, return values, receiver handling and exceptions.

Evidence, native Inspector results, logs, test XML and **527** source/reference
hashes are under `data/debug-only-tostring-cp311-2026-11-29/`. The working-tree
candidate is based on `c1a2ec8` and includes the earlier API-value output and XHR
constructor fixes. It reuses pinned V8 15.0.245.19 and rebuilds the native extension.
Wheel: `iv8-0.0.1-cp311-cp311-macosx_11_0_arm64.whl`; SHA-256:
`ccbd5e628b2163fbe18aafa8818231623a8a1f003736cbe615595dface353908`.
RECORD integrity, all Python facade files, native arm64 ABI/macOS 11.0 minimum
and bundled licenses pass verification. No shared SDK replacement or remote
release verification is claimed.
