# MON-A1 — existence and structural query tracing (`liv8 1.0.1`)

Date: `2026-12-11`

Status: **Locally verified on macOS arm64 / CPython 3.11.18 (`liv8 1.0.1` working-tree candidate); cross-platform release lanes pending.**

## Approved scope

`MON-A1` is Stage 1 of Mainline A (trace-microscope completeness). It closes silent
existence and structural reflection blind spots in `Page(mode="debug")` while keeping
`Page()` / `Page(mode="prod")` on pristine V8 builtins and unchanged runtime semantics:

1. **Instance `in` operator observation (`HAS <target>.<prop> -> true/false`)**:
   - `HostObject` wrappers (`navigator`, `document`, DOM nodes/elements, `screen`,
     `location`, `history`, `performance`, `console`, `visualViewport`, `scheduler`,
     `crypto`, `crypto.subtle`, `navigator.storage`, `WindowShellHost` namespaces/shells,
     etc.), `PluginArray` / `MimeTypeArray` / `Plugin`,
     `NamedNodeMap` / `DOMStringMap`, `HTMLCollection` / `HTMLAllCollection`,
     `Storage` (`localStorage` / `sessionStorage`), and `CSSStyleDeclaration`
     (including `script_call_end` `return_summary` population for script-backed
     `has` / `own_keys` / `get_own_property_descriptor` / `delete` completions) record
     completed `has` events (`outcome="returned"`,
     `return_summary="boolean:true"|"boolean:false"`) when queried via `'prop' in target`.
   - Each intercepted instance template pairs its `NamedPropertyQueryCallback` (and
     `IndexedPropertyQueryCallback` where present) with a descriptor callback and
     same-instruction `SetProperty -> CreateDataProperty` query suppression so V8's
     internal `GetOwnPropertyDescriptor` / `CreateDataProperty` paths during property
     assignment or unwrapped descriptor reads do not emit false-positive `has` events.

2. **Unified native API target resolution for explicit query wrappers**:
   - Extends `AccessTrace` target resolution beyond `HostObject` wrappers to `window`
     (`globalThis` / `self` / `top`), WebIDL `Interface.prototype` objects and interface
     constructors, `Storage` instances (`localStorage` / `sessionStorage`), live
     `HTMLCollection` / `HTMLAllCollection` instances, and registered native API value
     objects (`MutationRecord`, `FileReader`, etc.).
   - Plain user JavaScript objects (`{}`, `[]`, user functions/classes), JS language
     intrinsics (`Object.prototype`, `Function.prototype`, `Array.prototype`), and
     `Proxy` objects are not resolved as direct native targets (`CSSStyleDeclaration`
     retains its own runtime Proxy traps without duplicate outer events, user `Proxy`
     traps are never unwrapped before trap entry, and `seq == 0` passthrough calls do
     not push `AccessOriginKind::kRuntime` over downstream Proxy traps or user getters).
   - Frozen M9/M10 `watch_reflect_*` / `watch_object_keys` hit schemas remain unchanged.

3. **Debug-only structural and definition query wrappers**:
   - Installed eagerly during `Page(mode="debug")` construction and across `load()`
     generations (never in `Page()` / `Page(mode="prod")`), so even first-line script
     aliases cached in `debug` mode are observed:
     - Existence: `Reflect.has` (`length=2`), `Object.hasOwn` (`length=2`),
       `Object.prototype.hasOwnProperty` (`length=1`) -> `has`
     - Descriptors: `Object.getOwnPropertyDescriptor` (`length=2`),
       `Reflect.getOwnPropertyDescriptor` (`length=2`) -> `get_own_property_descriptor`;
       `Object.getOwnPropertyDescriptors` (`length=1`) -> `get_own_property_descriptor`
       with `member="*"` (suppressing internal native-data getter noise during bulk
       descriptor materialization)
     - Own-key enumeration: `Object.keys` (`length=1`),
       `Object.getOwnPropertyNames` (`length=1`),
       `Object.getOwnPropertySymbols` (`length=1`),
       `Reflect.ownKeys` (`length=1`) -> `own_keys`
     - Definition / deletion on non-interceptor native targets (`window`,
       `Interface.prototype`, constructors): `Object.defineProperty` (`length=3`),
       `Reflect.defineProperty` (`length=3`) -> `define_property`;
       `Reflect.deleteProperty` (`length=2`) -> `delete`

## Explicit V8 boundary

Raw `'prop' in window` and `'prop' in Interface.prototype` remain intentionally
unintercepted at the C++ `NamedPropertyQueryCallback` layer: V8 15.0's
`PropertyCallbackInfo<Integer>` exposes only `Holder()` without `This()` or the
`LookupIterator` operation kind, so an own query interceptor on `global` or shared
interface prototypes would also fire during top-level `var`/`function` global
declarations (`DeclareGlobals`) and prototype-chain read-only checks on ordinary
assignments (`window.x = 1`, `element.custom = 1`). Explicit `Reflect.has`,
`Object.hasOwn`, and `hasOwnProperty` queries on `window` and `Interface.prototype`
are covered by the debug-only wrappers above.

## Verification & artifact evidence (`2026-12-11`)

- **Git base (`HEAD`)**: `d98974fbb6007b59104c4dbb780f5e5513b67cb0` (`liv8 1.0.0`, tree `4311e0b37faa8a3e4e60002e6b9fd5168f4ec5a2`), with working-tree build inputs frozen in `data/mon-a1-2026-12-11/source-manifest.json` (`205` total build inputs; `15` modified from `1.0.0`).
- **Built wheel**: `data/mon-a1-2026-12-11/dist/liv8-1.0.1-cp311-cp311-macosx_11_0_arm64.whl` (`11,670,664` bytes), SHA-256 `050d4ae9c9b055ff7a997df093c16baaaa5fa464ec44d3a7f1265ce2abaaef5e`.
- **Isolated installation**: `data/mon-a1-2026-12-11/venv` (`CPython 3.11.18`, `V8 15.0.245.19`); all `14` packaged `liv8/*` files verified byte-for-byte in `data/mon-a1-2026-12-11/installation.json`. User environments and historical `1.0.0` / `0.0.3` / `0.0.2` / `0.0.1` wheels remain untouched.
- **Test results** (`data/mon-a1-2026-12-11/verification-manifest.json`):
  - Focused (`22` modules, `data/mon-a1-2026-12-11/focused.log`): **278 passed**
  - Move-audit (`2` modules, `data/mon-a1-2026-12-11/move-audit.log`): **83 passed**
  - Full offline regression suite (`data/mon-a1-2026-12-11/full-isolated.log`): **3756 passed, 2 skipped**
  - Release gates updated in `.github/workflows/release-macos.yml`, `.github/workflows/release-windows.yml`, and `tools/build_linux_wheels.sh` to include `test/test_mon_a1_existence_and_structural_queries.py`; cross-platform release lanes remain pending.
