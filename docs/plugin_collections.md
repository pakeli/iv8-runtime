# Native navigator plugin and MIME collections

Date: `2026-11-29`

Status: **Implemented and locally verified on macOS arm64 / Python 3.11;
cross-platform release verification pending.**

The user requests implementing navigator.plugins and its related native objects.
Replace the former frozen empty arrays with native PluginArray and MimeTypeArray,
and supply Plugin/MimeType instances through those collections. Keep the existing
pdfViewerEnabled configuration and its default false value. True selects the
captured Chrome PDF profile (five plugins and two MIME types); false selects
empty native collections. This describes JS-visible metadata, not PDF rendering
or loading system plugins.

## Contract

- Install Plugin, PluginArray, MimeType and MimeTypeArray as browser-shaped native
  interface objects with illegal public constructors. Getters/methods, prototypes,
  native source, descriptors, iterator identities, receiver errors and conversion
  order follow the offline Chrome reference under test/fixtures/plugin_collections.
- navigator.plugins and navigator.mimeTypes keep stable collection identities per
  Page generation. Numeric and named lookup, item/namedItem, length and refresh
  follow the captured populated and empty profiles. Property misses return
  undefined; item/namedItem misses return null. Preserve readonly legacy property
  behavior, enumeration, expando support and mutation/extensibility outcomes.
- refresh() and falsy arguments keep the fixed profile unchanged. Truthy
  refresh requests use the existing Page reload-intent queue and return
  undefined; they do not actually reload or navigate. ToBoolean does not invoke
  argument getters/coercion. This bounded host behavior follows the existing
  Location.reload model and is distinguished from Chrome's executed reload.
- PluginArray entries and navigator.mimeTypes entries retain browser-observed
  lookup identities. Plugin exposes name/filename/description/length and its MIME
  entries. Per-Plugin MIME lookups create separate wrappers as observed, while
  enabledPlugin refers to their owning Plugin. Navigator MIME entries refer to
  the first PDF plugin. Match measured relationships rather than sharing every
  MIME wrapper globally.
- Use C++ native objects and opt-in ObjectTemplate property handlers, not plain
  arrays or JavaScript Proxy wrappers. Only plugin-family collections opt into
  these handlers; existing HostObject behavior remains unchanged. Fresh MIME
  wrappers must be reclaimable by GC. No extra getters/coercions may run for logs.
- Reload recreates generation-bound objects and invalidates old JSValue handles;
  Page instances remain isolated and dispose releases all retained V8 handles.
  Debug records existing supported property/method operations and their results;
  prod remains quiet. No manual tracing/report API or public configuration option
  is introduced.

The native collection handlers record successful indexed/named reads in addition
to the shared IDL getter/method log path. Direct exotic readonly writes, deletion
attempts and the original Array.values iterator are not given new standalone
trace hooks; existing Object/Reflect query wrappers keep their own coverage.
These boundaries do not change the observed values or collection behavior.

## Browser reference and validation

Capture both fresh Chrome profiles: normal PDF viewing and the real browser
preference plugins.always_open_pdf_externally=true. The latter reports
pdfViewerEnabled=false and empty native PluginArray/MimeTypeArray collections.
Use local data: documents with external DNS/background network disabled. Record
version, execution conditions and probe hashes; tests consume fixtures offline.

Focused checks cover the native interfaces, all collection lookups, mutations,
conversion/brand errors, identity, debug/prod, isolation, reload and GC. Migrate
the old frozen-array assertions without relaxing unrelated behavior. Build the
macOS arm64 / Python 3.11 wheel first, then run the complete installed-wheel suite.
Cross-platform release validation and shared SDK installation remain separate.

## Implementation and validation

Plugin-family native hosts use one opt-in HostObject template setup hook. All
other hosts retain their previous interceptors. PluginArray/Plugin/MimeTypeArray
install native named/indexed handlers; MimeType opts out of interceptors so its
ordinary preventExtensions/freeze behavior remains available. Native descriptor
callbacks report readonly indexed values, while query attributes let V8 implement
the browser-observed assignments through a different receiver. Prototype Proxy
visibility uses metadata only and never adds an extra has trap.

The populated profile has nine stable Page/generation-owned native objects.
Plugin MIME reads use ephemeral hosts with only the owning Plugin retained; weak
collection releases them and their trace identities when JS no longer holds them.
Tests verify both retained MIME survival and reclamation after release. The empty
profile creates only the two native collections.

Browser evidence includes both actual PDF preference profiles, separate receiver/
Proxy-prototype edge captures, and a one-shot CDP capture confirming truthy refresh
requests reload. These files live under `test/fixtures/plugin_collections/` and
are consumed offline. No browser engine or network service runs during pytest.

Local results: **181 focused passed, 1 skipped**; the full installed-wheel suite
passes **3712 tests, 2 skipped**; the move-audit module passes **43 tests**. The new
module adds **28 cases** across profile/mode/reload, getters and methods, mutation,
identity, conversion and brand errors, logging, GC and bounded refresh. Earlier
frozen-array assertions were migrated to native-collection expectations while
preserving unrelated checks.

This working-tree candidate is based on `c1a2ec8` and includes the prior logging,
XHR and Plugin-interface work. Logs, test XML, captures and **541** exact
source/reference hashes are under `data/plugin-collections-cp311-2026-11-29/`.
The pinned V8 15.0.245.19 monolith is reused; the native extension is rebuilt for
Python 3.11.18 / macOS arm64. Wheel:
`iv8-0.0.1-cp311-cp311-macosx_11_0_arm64.whl`, SHA-256
`fdc80600ecc52f1d640e8a10b7aa1d77fa5b448bed4d7b36710d6a03967985e3`.
Wheel RECORD, packaged Python files, native arm64 ABI/macOS 11.0 minimum and
bundled licenses pass verification. No remote release or shared SDK deployment
is claimed.
