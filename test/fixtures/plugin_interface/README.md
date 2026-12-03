# Plugin interface browser reference

Captured on **2026-11-29** using **Google Chrome 158.0.8127.88**, macOS arm64,
in a fresh temporary headless profile. `chrome.json` records the actual UTC
timestamp, browser/OS, command flags and probe/HTML SHA-256. The document uses a
`data:` URL; external DNS and background networking are disabled. No business
site, plugin installation or network request is exercised.

`probe.js` is a function expression. The `result.interface`,
`invalid_receivers`, `constructor_arguments`, `invalid_receiver_side_effects`
and `iterator` sections define the currently selected Plugin interface slice.
The `planning` section is reference-only evidence for later PluginArray,
MimeTypeArray, MimeType and `navigator.plugins` work. It does not require those
objects or real plugin instances in the current iv8 slice.

## Selected interface

- `Plugin` is a native function named `Plugin`, length zero, with an own
  non-writable/non-enumerable/non-configurable `prototype`. It has the internal
  constructor capability, but invoking it directly throws `TypeError: Illegal
  constructor`; `new Plugin()` throws `TypeError: Failed to construct 'Plugin':
  Illegal constructor`. User-supplied arguments are not converted first.
- `Plugin.prototype` inherits Object.prototype. Its ordered own keys are
  `name`, `filename`, `description`, `length`, `item`, `namedItem`, `constructor`,
  `Symbol.toStringTag`, and `Symbol.iterator`.
- The four getters are native, length zero, enumerable/configurable, with no
  setters. `item` and `namedItem` are named native non-constructable methods of
  length one. Their descriptors are writable/enumerable/configurable.
- Invalid receivers, including the prototype, objects forged from it and
  Proxies, throw `TypeError: Illegal invocation` before inspecting arguments.
- The tag is the readonly, non-enumerable, configurable string `Plugin`.
  The iterator is exactly `Array.prototype.values`, with writable,
  non-enumerable, configurable descriptor. It works on ordinary arrays and
  array-like objects without Plugin branding; null/undefined receivers fail.

## Later collection evidence

This captured PDF-enabled profile exposes five Plugin entries: PDF Viewer,
Chrome PDF Viewer, Chromium PDF Viewer, Microsoft Edge PDF Viewer and WebKit
built-in PDF. Their filename is `internal-pdf-viewer`, description is
`Portable Document Format`, and each has two MIME entries (`application/pdf`
and `text/pdf`, suffix `pdf`). `navigator.mimeTypes` has those two MIME names.

The collection objects use PluginArray/MimeTypeArray prototypes, not Array;
their own numeric properties are enumerable while named properties are not.
The captured element descriptors are readonly and configurable, and the
collections are not frozen. PluginArray supplies length/item/namedItem/refresh
and an Array.values iterator. Its public constructor is illegal, like Plugin.

The fixture records individual identity relationships rather than assuming all
lookups share a wrapper. In this capture PluginArray and navigator.mimeTypes
repeat lookups are stable; Plugin's MIME lookups produce distinct wrappers,
whose `enabledPlugin` remains stable and points back to the containing Plugin.
Future implementation should verify these relationships and relevant empty/PDF-
disabled profiles separately. This capture does not establish behavior when
`pdfViewerEnabled` is false, changing installed plugins, real PDF rendering or
plugin loading.

The capture helper, browser stdout/stderr and full results are kept under the
ignored `data/plugin-interface-cp311-2026-11-29/` directory. Tests consume the
committed fixture offline and verify its probe hash; they do not start Chrome.
