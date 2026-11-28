# Native host types in mode logs

Date: `2026-11-28`

Status: **Implemented and locally verified; cross-platform release validation
pending.** The user requests
more informative output than the generic `<HostObject>` marker.

Mode logs now target the native interface type for a directly known host value:
`GET window.document -> <HTMLDocument>`, `GET window.navigator -> <Navigator>`,
and `CALL document.querySelector(...) -> <HTMLDivElement>` when that is the
returned host type. Argument, assigned-value, result and explicit intrinsic
receiver positions use the same type metadata. Cookie/string/number values and
the public mode-only control contract are unchanged.

Type labels are captured from the direct native HostObject backing's interface
key. They do not inspect JS constructor/name/prototype/tag properties, call
toString/valueOf, unwrap a Proxy, enumerate fields, or retain extra JS handles.
Changing JS prototype metadata therefore does not spoof the native label. A
user-defined subclass continues to report its underlying native interface type.
Unknown hosts retain `<HostObject>`; ordinary objects/Proxies retain generic
object summaries. No object-property dumps or inferred instance IDs are added.

Existing internal summary-kind strings remain unchanged; optional native-type
metadata is carried separately so native instrumentation regression assertions
still distinguish host_object from object without depending on display text.
The formatter consumes captured metadata only. These are private mode batches,
not a reinstated public trace/read/report API.

Validation covers actual debug output, parameters/returns/setters/receivers,
native identity after JS metadata mutation, no extra getter/Proxy trap execution,
unknown fallback, exception behavior and the full installed-wheel suite.

## Local verification

Fresh macOS arm64 / Python 3.13 wheel: **210 focused passed**; full
**3608 passed, 2 skipped**, no exclusions. Fourteen new cases cover formatting,
real output, hostile metadata getters, Proxy/revoked Proxy, forged prototypes,
native subclasses, argument positions, setters, intrinsic receivers and GC.
Existing raw summary-kind assertions remain unchanged. Generic fallback tests
are retained; only concrete native text expectations are updated.

Native metadata capture is best effort and never performs JS property lookup.
The native callback helper allocates a positional argument-type array only when
a known host argument exists. Exceptions obtaining optional type text fall back
to an unknown type.
An async PerformanceMark trace remains printable after its native wrapper is
garbage-collected, with the ephemeral host count returning to zero.

Artifacts, logs, source hashes and native/wheel hashes are under
`data/mode-host-types-2026-11-28/`. Wheel SHA-256:
`cb5283673cb6e7bb53b41628daabf7b0ff6f68974b146b1f32e775b0e20877f8`.
This candidate includes the preceding mode-only API removal;
earlier release/CI successes do not verify these new changes across platforms.

## Committed-source build (`2026-11-28`)

Source `c1bcf7412a4bb47ae3c6f7a88a70b2c50da0354e`, tree
`117e0fe1faf22ea44d41bd0f8bdc4b5678d6aad8`, was built in a fresh local build
directory for macOS arm64 / Python 3.13.5. The extension links the existing
pinned V8 15.0.245.19 monolith; the V8 engine itself was not rebuilt. The wheel
was installed into an isolated target directory and passes **334 focused tests**
and the full suite: **3608 passed, 2 skipped**.

Wheel RECORD hashes, all eight packaged Python source files, native arm64
architecture, macOS 11.0 minimum version, V8 runtime metadata and bundled licenses
were checked. The native binary matches the earlier locally verified binary.
The fixed source/deletion hashes, logs, test XML, installed package and wheel are
under `data/commit-v8-2026-11-28/`. Wheel SHA-256:
`948640c790e6849a9028350a949fc3e617ebff8714f82287d82f61d0a0c6bfe1`.
This is local build validation; cross-platform release validation remains pending.


## Priority Python 3.11 build (`2026-11-28`)

The user confirms that macOS arm64 / Python 3.11 must be built first. The earlier
Python 3.13 build remains historical evidence; this Python 3.11 artifact is now
the primary local deliverable. Source `2a8388530f84678f938874eaaaae7fd5325cd67c`,
tree `6751eb17cb7862f1287296386dc7978cf66bcc0a`, contains the same runtime and
523 verified source/deletion hashes as `c1bcf74`.

A fresh Python 3.11.18 build links the existing pinned V8 15.0.245.19 monolith.
The wheel is `iv8-0.0.1-cp311-cp311-macosx_11_0_arm64.whl`; its extension is
`_core.cpython-311-darwin.so`. A separate installation passes **334 focused tests**
and the full suite: **3608 passed, 2 skipped**. Actual JS execution and mode logs,
wheel RECORD hashes, all eight Python facade files, bundled licenses, arm64
architecture and the native macOS 11.0 minimum were verified.

Artifacts, test XML, logs and the complete verification manifest are under
`data/commit-v8-cp311-2026-11-28/`. Wheel SHA-256:
`f40ec35ae8b3832f64fdf0af13aeda53422f91fed97fab8546674a16f3f88a60`.
The shared SDK was not installed, and cross-platform release validation remains
pending for this runtime change.
