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
It allocates a positional argument-type array only when a known host argument
exists, and exceptions obtaining optional type text fall back to an unknown type.
An async PerformanceMark trace remains printable after its native wrapper is
garbage-collected, with the ephemeral host count returning to zero.

Artifacts, logs, source hashes and native/wheel hashes are under
`data/mode-host-types-2026-11-28/`. Wheel SHA-256:
`cb5283673cb6e7bb53b41628daabf7b0ff6f68974b146b1f32e775b0e20877f8`.
This candidate includes the preceding mode-only API removal;
earlier release/CI successes do not verify these new changes across platforms.
