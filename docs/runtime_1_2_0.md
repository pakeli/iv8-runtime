# liv8 1.2.0 scope · 2026-12-13

One local CPython 3.11 macOS arm64 wheel after all three changes. Keep the
1.1.0 release and its installation intact. The public Python signatures, normal
debug text and JS API surface stay fixed. No new browser features or transport.

## 1. Host installation and constructor dispatch

A failed required installation step aborts the new generation. A caught V8 error
keeps its JS details, otherwise the failure names the installation stage. Release
native handles before destroying the isolate, including when construction throws.
A failed native installation during reload leaves the Page disposed. The old
generation was already invalidated. Python input validation still precedes
replacement. User script errors after installation keep the partial document
available as before. Only an explicit DocumentFragment dispatch creates that
node. Preserve the reference-specific NewTarget and argument rules.

## 2. Diagnostic buffers

Limit debug batches to 16,384 synchronous operations and 8 MiB of text metadata.
Account for asynchronous records separately with an 8 MiB payload budget and
existing count limits. Drop whole records and report losses. Keep ordinary values
and exceptions intact. No additional filtering API. The limits concern retained
diagnostics, not V8 heap size or the total memory of the process.

## 3. Page internals

Keep Page-specific timer, animation and idle scheduling in a generation-owned
event loop. The context keeps the isolate, operation guard, microtask checkpoint
and lifetime boundary. Clear scheduler handles before isolate disposal. Group
Page installation in its existing order. Preserve same-Page storage semantics,
explicit pumps, watch registrations and debugging across successful reloads.

## Local acceptance

Compare the installed baseline and candidate, run focused pytest before the full
offline suite, exercise reloads, scheduling and debug pressure, verify wheel
identity, metadata and contents. The 1.2.0 candidate was local only.

## 1.2.1 release scope

Keep the three changes and expose the missing setup message as a Python
RuntimeError when V8 supplied no exception. Preserve the original JS error
when present. Rerun the failing test on the installed macOS CPython 3.11
wheel before expanding to CPython 3.11–3.14 on macOS arm64, Linux x86-64
and Windows x64. Publish the twelve checked wheels with SHA-256 sums.
Exclude the release tag from rebuilds to preserve the audited binaries.
