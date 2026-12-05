# Plugin native interface

Date: `2026-11-29`

The subsequent user-approved native collections are now implemented; see
`plugin_collections.md`. The interface-only boundary and evidence below describe
the preceding stage, when navigator.plugins/mimeTypes were still empty arrays.

Status: **Implemented and locally verified on macOS arm64 / Python 3.11;
cross-platform release verification pending.**

The user requests the global Plugin native interface and an explanation of how
navigator.plugins and PluginArray should be implemented. This slice installs
Plugin and its defining prototype only. It does not replace the current frozen
empty navigator.plugins/mimeTypes arrays or create browser plugin instances.

## Native interface contract

Use Chrome 158.0.8127.88's offline reference under
`test/fixtures/plugin_interface/`. Plugin is a native length-zero interface
function, with its own prototype and constructor internal method. Calling it
throws TypeError `Illegal constructor`; construction throws TypeError
`Failed to construct 'Plugin': Illegal constructor`. It cannot create Plugin
instances from page JavaScript.

Plugin.prototype inherits Object.prototype and exposes four readonly native IDL
getters (`name`, `filename`, `description`, `length`), length-one native methods
`item` and `namedItem`, `constructor`, the Plugin Symbol.toStringTag and
Symbol.iterator in the observed own-key order. Iterator is the original
Array.prototype.values function, including generic array-like receiver behavior.
Property flags, function metadata, receiver checks and error/coercion order match
the reference. Plain, forged and Proxy receivers cannot bypass native branding.

Reuse the native interface registry and HostObject member binding paths for
normal mode logs and rejection logs. No JavaScript wrapper, fake native-source
string, new public Python API or M1 kernel change is introduced. There are no
Plugin-backed instances in this slice; installing the interface alone does not
claim that navigator.plugins is a PluginArray.

## Planned PluginArray and navigator.plugins relationship

The reference also captures the live browser collections for planning. A later
implementation should provide one stable native PluginArray per Page generation
at navigator.plugins, with native length/item/namedItem/refresh and the observed
indexed/named lookup, enumeration, descriptors, iteration and readonly behavior.
This is not an Array and is not frozen. The captured array supports stable
indexed/item/namedItem/named-property Plugin lookup, with enumerable numeric
indices and non-enumerable names. Missing property lookup returns undefined;
out-of-range item and unknown namedItem return null. Keep the original
Array.prototype.values iterator identity and native method receiver/coercion rules.
Each entry is a native Plugin instance using this interface's prototype and
carrying its own metadata and MIME-type entries. Indexed, item, namedItem and
iteration lookup must follow the captured browser identity rules; do not assume
every access path necessarily shares the same wrapper.

MimeType and MimeTypeArray must be planned together with the plugin entries,
including the identity relationships between each Plugin's MIME entries,
navigator.mimeTypes and enabledPlugin. The captured PDF-enabled Chrome profile
contains five PDF plugin entries and two MIME types. Follow measured browser
configuration and cross-links; do not substitute plain JS arrays or arbitrary
invented plugin data. The current pdfViewerEnabled flag alone still does not
populate navigator.plugins.

The captured PluginArray and navigator.mimeTypes objects are stable, as are
their direct entry lookups. MIME objects obtained through an individual Plugin
are new wrappers on repeated lookup, while their enabledPlugin points back to
that Plugin. Use Page/generation-owned metadata with the measured wrapper
lifetimes instead of assuming all paths share one cached MimeType object.
The PDF-enabled fixture records PDF Viewer, Chrome PDF Viewer, Chromium PDF
Viewer, Microsoft Edge PDF Viewer and WebKit built-in PDF, each exposing
application/pdf and text/pdf. A PDF-disabled browser profile was not captured;
its collection behavior must be measured before claiming that future profile.

This models browser-exposed metadata, not loading actual native plugins or
rendering PDF files. The subsequent collection slice needs its own approved
boundary and browser-derived tests. Build/validation for this interface slice
starts with macOS arm64 / Python 3.11; cross-platform release is separate.

## Local verification and artifact

The interface and invalid-receiver/iterator tests reuse the actual Chrome probe;
the real plugin collections in the fixture are planning evidence only. The new
11 tests fail on the prior wheel because Plugin is absent and pass on the new
wheel. Five focused modules pass **155 tests**, the installed full suite passes
**3684 tests, 2 skipped**, and the move-audit module passes **43 tests**. Checks
cover prod/debug, construction before load and after reload, descriptors, native
sources, illegal receivers, side-effect safety, output, isolation and the
unchanged frozen-array placeholder profile.

This working-tree candidate is based on `c1a2ec8` and includes the previously
validated logging and XHR fixes. Exact hashes for **533** source/reference paths,
test XML/logs, browser capture and wheel/native metadata are under
`data/plugin-interface-cp311-2026-11-29/`. V8 15.0.245.19 is reused; the native
extension is rebuilt for Python 3.11.18 / macOS arm64. Wheel:
`iv8-0.0.1-cp311-cp311-macosx_11_0_arm64.whl`, SHA-256
`a16090a0f4424a57e823dae1931ac4aa8cc06ff7fa713ca199adfbc488e10f3c`.
RECORD integrity, all packaged Python files, native arm64 ABI/macOS 11.0 minimum
and bundled licenses pass verification. No shared SDK replacement or remote
release validation is claimed.
