# Native plugin collection browser references

Captured on **2026-11-29** with **Google Chrome 158.0.8127.88**, macOS arm64,
using a new temporary headless profile for each case. The fixtures record the
actual UTC capture time, browser/OS, flags, preferences and probe/HTML hashes.
Main and edge probes run on inline `data:` pages. Background networking and
external DNS are disabled; no business page, plugin installation or HTTP request
is part of the captures. Tests consume these files offline.

## Profiles and entry points

- `probe.js` is a function expression. `chrome_enabled.json` and
  `chrome_disabled.json` each store its complete return value in `result`.
- PDF support is controlled through the real Chrome profile preference
  `plugins.always_open_pdf_externally`: false produces `pdfViewerEnabled=true`,
  five Plugin entries and two navigator MIME entries; true produces
  `pdfViewerEnabled=false` and two empty native collections. No property is
  monkeypatched to simulate the disabled profile.
- `edge_probe.js` covers inherited receivers and a Proxy in the prototype chain.
  `chrome_edges.json.profiles.enabled` and `.disabled` contain independent
  captures with their own `result` and the edge-probe hash. The main probe is
  unchanged by these additional cases.
- `chrome_refresh_truthy.json` records a separate, single CDP evaluation of
  truthy refresh arguments on `about:blank`. It embeds its probe and hash,
  profile conditions and normalized navigation reasons.

## Main result sections

`conditions` contains only the PDF support flag. `interfaces` records native
constructor/prototype shape for Plugin, PluginArray, MimeTypeArray and MimeType.
`collections` records tags, prototypes, keys, descriptors and values.
`lookups`, `conversions` and `invalid_receivers` distinguish absent-property
undefined from method null results, argument count/type conversions and brand
errors. `identities` records exact lookup identity relations. `prototype_shadow`
and `mutations` capture the platform objects' non-ordinary property behavior.
`refresh` covers omitted/falsy arguments without navigation.

The global PluginArray/MimeTypeArray objects and their entry lookups are stable.
Plugin's MIME lookups create distinct wrappers on repeated reads; each wrapper's
enabledPlugin remains stable and points to its containing Plugin. Global
navigator.mimeTypes entries instead use the first PDF plugin as enabledPlugin.

## Property behavior relevant to implementation

PluginArray, MimeTypeArray and Plugin expose enumerable numeric keys and
non-enumerable native names. Native element descriptors are readonly and
configurable, but writes and definitions on those entries return success while
leaving them unchanged. Unknown numeric indices likewise ignore writes/defines.
Deleting an existing native element returns false; deleting an absent index
returns true. Unrecognized ordinary names support normal expando properties.
These three platform objects reject preventExtensions/seal/freeze and remain
extensible. MimeType itself is an ordinary extensible host object and can be
prevented from extending or frozen.

A data property of the same name on the collection prototype shadows its named
entry. In that state own-descriptor lookup and hasOwn report absence, while
Reflect.ownKeys still lists the native name. namedItem continues to return the
native entry. Defining a real own shadow is possible, and deleting the shadows
restores ordinary named lookup.

For a different assignment receiver, existing and absent numeric keys can
create an ordinary own property on that receiver; an existing native named key
rejects the write. A Proxy prototype hides native named properties in this
capture: reads fall through to its get trap without an extra has trap; own
descriptor/hasOwn queries do not execute either trap, and `in` reaches only its
has trap. First exceptions retain their identity. These rules are separately
captured in the edge fixture rather than inferred from ordinary data properties.

## Refresh boundary

Falsy refresh calls return undefined and leave the collection available.
Truthy arguments (true, 1, an object and a Symbol) also return undefined;
Boolean conversion does not run object getters. In both PDF profiles Chrome
then requests page reload, observed as CDP navigation reason `reload`.

Calling truthy refresh in a DOMContentLoaded probe would continuously reload
that probe, so the separate CDP capture executes it only once, outside load
handlers. Native runtime tests must keep their approved offline navigation
boundary explicit rather than treating these Chrome reload requests as evidence
of an automatic runtime navigation implementation.

Capture helpers, raw DOM/stderr, supplementary descriptor-edge checks and the
full CDP navigation event log are under the ignored
`data/plugin-collections-cp311-2026-11-29/` directory.
