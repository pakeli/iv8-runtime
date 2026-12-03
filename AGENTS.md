# AGENTS.md

This file defines project-specific guidance for the `iv8-runtime` repository.

## Project Scope

- Build a Python native extension that embeds Google V8.
- Use C++20, pybind11, CMake, scikit-build-core, and pytest.
- M1 covers only V8 initialization, `JSContext`, JavaScript evaluation, value conversion, exception translation, disposal, and isolated multi-context execution. **M1 is complete** — the two rules below are its historical boundary, kept because they still describe what belongs *outside* the kernel.
- Do not implement browser APIs, DOM, networking, timers, DevTools, or Python callbacks *in the M1 kernel*. The hosted `Page` runtime (M2–M8) and the DevTools/monitoring layer (M9–M10) own those concerns instead, each within its own milestone boundary; see `docs/runtime_surface.md`.
- Work at `HEAD` is milestone-scoped, not M1-scoped: implement what the current milestone approves and nothing beyond it. Networking, executed session-history traversal/cross-document navigation, and JS→Python callbacks remain unimplemented. JET-01 approves bounded same-document History state/URL updates in the Page host layer; see `docs/jetstar_environment_repair.md`.

## Architecture Rules

- Pin an explicit V8 release; never build against V8 `master` by default.
- Use one `v8::Isolate` and one ArrayBuffer allocator per `JSContext`.
- Keep process-wide V8 platform initialization separate from context-owned resources.
- Keep pybind11 registration thin. Put V8 execution, conversion, and exception logic in dedicated C++ modules.
- Release the Python GIL while compiling or executing JavaScript.
- Acquire the Python GIL before creating Python values or raising Python exceptions.
- Do not permit concurrent execution of the same `JSContext`; reject it or serialize it explicitly.
- Destruction and `dispose()` must be idempotent and must not throw from C++ destructors.
- Avoid unchecked `ToLocalChecked()` calls on fallible V8 operations.
- Preserve JavaScript exception names, messages, source locations, and stack traces.

## Coding Rules

- Place imports and includes at the top of each file.
- Use descriptive lowercase Python names with underscores.
- Use descriptive C++ type and method names consistent with the architecture documents.
- Avoid one-letter variable names except for conventional short loop indices.
- Keep changes small and aligned with the current milestone.
- Do not add abstractions for unapproved future features.
- Do not introduce Boost.Python, Node.js, QuickJS, or another JavaScript engine.

## Browser Compatibility Rules

- Use the target real browser as the reference for each hosted `Page` API's
  presence, implementation kind, observable shape, and behavior. Record browser
  version and execution conditions with comparison fixtures.
- Within each approved API slice, provide the native methods exposed by the
  reference browser through native bindings, including their engine-generated
  `Function.prototype.toString` behavior. Track missing browser APIs and profile
  differences explicitly in the runtime surface and task queue.
- Derive each function's `name`, `length`, native source, own `prototype`,
  constructability, inheritance, descriptors, receiver rules, identity, results,
  and exceptions from that API's browser reference. Set constructor behavior and
  prototype ownership accordingly, including browser-supported constructors.
- Choose the creation path that matches the browser-observed function kind.
  `make_web_method` fits the current named, non-constructable native operations.
  Constructor bindings and other function kinds follow their reference behavior
  and approved contracts.
- Apply browser comparisons to HostObject methods, Window globals, Storage
  callbacks, and separate native callback installation paths. Add or extend
  offline fixtures and focused tests for each new or changed binding, with
  per-API browser-derived expectations such as those in
  `test/test_webidl_environment_semantics.py`.
- Preserve **anonymous native + constructable + own `prototype`** as the concrete
  Customs mismatch found on 2026-11-07. Those controls reproduced HTTP 400 with
  that combination and HTTP 200 after correcting either naming or
  constructability. Use the browser reference to determine each API's required
  shape. Evidence and attribution limits are in `docs/native_binding_regression.md`
  under "Native method binding attribution".

## Repository Layout

- Store architecture and planning documents under `docs/`.
- Store Python package files under `python/liv8/`. The distribution and import
  namespace are `liv8` from package version `0.0.2`; the repository and native
  C++ namespace remain `iv8-runtime` and `iv8`.
- Store public C++ headers under `include/iv8/`.
- Store native implementation under `src/`.
- Store tests under `test/`.
- Store generated caches, downloaded archives, V8 source trees, and build outputs under `data/` or ignored build directories.

## Documentation Rules

- Keep the handoff set in sync after every milestone: the boundary doc and
  report, `docs/current_status.md`, `docs/next_tasks.md`,
  `docs/decision_log.md`, `docs/runtime_surface.md`, and `CLAUDE.md`.
- Distinguish **latest verified** from **latest implemented, verification
  pending**. Mark a milestone verified only after every release lane is green,
  and record trees, run IDs, artifact IDs, and passed/skipped counts.
- Update test counts from actual output, use absolute dates, and sweep stale
  `next`/`pending`/numbering references before committing.
- Use path-limited commits; never include user-owned files or environment
  directories.

## Package Versions and Changelog

- User requirement, 2026-12-02: whenever changed iv8 code is compiled into a new
  build, increment the package version first and record what changed in that
  version. Do not deliver or install different source revisions under a reused
  version number. The historical installed baseline was iv8 0.0.1; the package rename
  uses liv8 0.0.2. For subsequent builds, derive the next version from the actual
  project metadata and changelog instead of treating 0.0.2 as a constant.
- `pyproject.toml` `[project].version` is the only package-version source. Keep
  it independent of the pinned V8 version. Default to incrementing the patch
  component for the current incremental repair/compatibility work.
- Maintain the root `CHANGELOG.md`, newest version first. Before building, add
  the version/date, concrete changes and known limits; mark validation pending.
  After checks, record actual test results and local/cross-platform status,
  source commit plus a manifest for uncommitted changes, wheel names/platforms
  and SHA-256 hashes. After installation, record the target environment and link
  the installation/backup receipt. Link detailed reports rather than copying
  all their logs into the changelog.
- Preserve old version records and wheels. Different platform/ABI wheels for
  one version must refer to the same recorded source revision. Historical 0.0.1
  builds reused a version; retain their dates/hashes and do not invent retroactive
  version assignments.
- On a version bump, update active installation examples and current-version
  assertions as needed. Keep historical version references intact. Verify the
  built wheel metadata and installed `liv8.__version__` match the recorded version.

## Testing Rules

- Use pytest for Python-facing behavior.
- Add tests under `test/`.
- Start with focused tests for the changed behavior before running the full suite.
- Every lifecycle, conversion, exception, isolation, and threading requirement in `docs/test_plan.md` must have coverage before M1 is considered complete.
- Tests must not depend on network access.

## Change Control

- Treat `docs/api_contract.md` as the public M1 `JSContext` API contract — **not** as
  the whole current runtime contract. The later `Page` / DOM / monitoring surface is
  frozen by the per-milestone summaries; `docs/runtime_surface.md` indexes all of it.
- Treat `docs/architecture.md` as the source of truth for ownership and lifecycle.
- Treat `docs/stpyv8_reference.md` as design evidence, not as a compatibility requirement or source-copying instruction.
- If implementation requires changing either contract, update the document first and explain the reason.
- Do not expand M1 scope without explicit approval.
