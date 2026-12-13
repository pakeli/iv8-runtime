#!/usr/bin/env bash
#
# Build + repair + test distributable manylinux_2_28 wheels for cp311-cp314,
# INSIDE the manylinux_2_28 container, linking the pre-built V8 monolith and its
# bundled clang+lld from data/v8/ (produced by tools/build_v8_manylinux.sh).
# Set IV8_PYTHON_TAG=cp313-cp313 for the single-interpreter PR check; by default
# all four release interpreters are required, built, and tested.
# Phase 9 / Strategy A.
#
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"

# Modern libstdc++ (C++20) for the extension TUs, matching the monolith build.
dnf install -y gcc-toolset-14 >/dev/null 2>&1 || dnf install -y gcc-toolset-13 >/dev/null 2>&1 || true
GCC_TOOLSET_ROOT=""
for ts in 14 13; do
  if [ -f "/opt/rh/gcc-toolset-$ts/enable" ]; then
    # shellcheck disable=SC1090
    source "/opt/rh/gcc-toolset-$ts/enable"
    GCC_TOOLSET_ROOT="/opt/rh/gcc-toolset-$ts/root/usr"
    break
  fi
done
# Make the gcc-toolset discoverable by clang via /usr symlinks (correct include
# ordering; see build_v8_manylinux.sh for why CPLUS_INCLUDE_PATH is avoided).
if [ -n "$GCC_TOOLSET_ROOT" ]; then
  VER="$(basename "$(ls -d "$GCC_TOOLSET_ROOT"/include/c++/* | sort -V | tail -1)")"
  TRIP="$(basename "$(ls -d "$GCC_TOOLSET_ROOT"/include/c++/"$VER"/*-linux*)")"
  mkdir -p "/usr/lib/gcc/$TRIP" "/usr/include/c++"
  ln -sfn "$GCC_TOOLSET_ROOT/lib/gcc/$TRIP/$VER" "/usr/lib/gcc/$TRIP/$VER"
  ln -sfn "$GCC_TOOLSET_ROOT/include/c++/$VER" "/usr/include/c++/$VER"
  export LIBRARY_PATH="$GCC_TOOLSET_ROOT/lib64${LIBRARY_PATH:+:$LIBRARY_PATH}"
  export LD_LIBRARY_PATH="$GCC_TOOLSET_ROOT/lib64${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
fi

TC="$ROOT/data/v8/toolchain"
export PATH="$TC/bin:$PATH"  # so -fuse-ld=lld finds ld.lld
export CMAKE_ARGS="-DIV8_LINK_V8=ON -DCMAKE_C_COMPILER=$TC/bin/clang -DCMAKE_CXX_COMPILER=$TC/bin/clang++"
# Link with lld (CREL) and statically embed the GCC-toolset libstdc++/libgcc so
# the wheel stays portable on manylinux_2_28 (no new GLIBCXX runtime dep). CMake
# initializes the module/shared linker flags from LDFLAGS.
export LDFLAGS="-fuse-ld=lld -static-libstdc++ -static-libgcc"

# The PR gate selects one interpreter; releases keep the complete matrix.
PYTHON_TAGS=(cp311-cp311 cp312-cp312 cp313-cp313 cp314-cp314)
if [ -n "${IV8_PYTHON_TAG:-}" ]; then
  case "$IV8_PYTHON_TAG" in
    cp311-cp311|cp312-cp312|cp313-cp313|cp314-cp314)
      PYTHON_TAGS=("$IV8_PYTHON_TAG") ;;
    *) echo "Unsupported IV8_PYTHON_TAG: $IV8_PYTHON_TAG" >&2; exit 1 ;;
  esac
fi
PYTHONS=()
for tag in "${PYTHON_TAGS[@]}"; do
  PY="/opt/python/$tag"
  if [ ! -x "$PY/bin/python" ] || [ ! -x "$PY/bin/pip" ]; then
    echo "Required interpreter is missing: $PY" >&2
    exit 1
  fi
  PYTHONS+=("$PY")
done

rm -rf dist wheelhouse
mkdir -p dist wheelhouse

echo "==> build raw wheels"
for PY in "${PYTHONS[@]}"; do
  echo "--- $PY ---"
  "$PY/bin/pip" wheel . --no-deps -w dist
done

echo "==> auditwheel repair -> manylinux_2_28"
for whl in dist/*.whl; do
  auditwheel repair "$whl" --plat manylinux_2_28_x86_64 -w wheelhouse
done

echo "==> clean install + full test suite per interpreter"
for PY in "${PYTHONS[@]}"; do
  tag="$("$PY/bin/python" -c 'import sys;print("cp%d%d"%sys.version_info[:2])')"
  whl="$(ls wheelhouse/*"${tag}"-*.whl 2>/dev/null | head -1 || true)"
  [ -n "$whl" ] || { echo "Required wheel is missing for $tag" >&2; exit 1; }
  echo "--- test $tag: $whl ---"
  venv="/tmp/venv-$tag"
  "$PY/bin/python" -m venv "$venv"
  "$venv/bin/pip" install -q "$whl" "pytest>=7"
  ( cd /tmp && "$venv/bin/python" -c "import liv8; assert 'site-packages' in liv8.__file__, liv8.__file__; assert liv8._v8_linked, 'V8 not linked'; print('$tag import ok:', liv8._v8_runtime_version)" )
  ( cd /tmp && "$venv/bin/python" -m pytest "$ROOT/test/test_history.py" "$ROOT/test/test_epub_named_properties.py" "$ROOT/test/test_epub_binding_metadata.py" "$ROOT/test/test_presence_01_bom_events.py" "$ROOT/test/test_presence_02_dom.py" "$ROOT/test/test_presence_02_attributes.py" "$ROOT/test/test_presence_02_node_lifecycle.py" "$ROOT/test/test_presence_03_window.py" "$ROOT/test/test_presence_03_window_errors.py" "$ROOT/test/test_presence_03_window_shells.py" "$ROOT/test/test_presence_03_window_monitoring.py" "$ROOT/test/test_window_native_data_monitoring.py" "$ROOT/test/test_access_trace_history_global.py" "$ROOT/test/test_access_trace_api_references.py" "$ROOT/test/test_access_trace_attributes.py" "$ROOT/test/test_access_trace_bom_references.py" "$ROOT/test/test_access_trace_dom_helpers.py" "$ROOT/test/test_access_trace_events.py" "$ROOT/test/test_access_trace_legacy_globals.py" "$ROOT/test/test_access_trace_old_window_calls.py" "$ROOT/test/test_access_trace_script_apis.py" "$ROOT/test/test_access_trace_value_objects.py" "$ROOT/test/test_page_monitoring_mode.py" "$ROOT/test/test_access_trace_origins.py" "$ROOT/test/test_access_trace_generic_bindings.py" "$ROOT/test/test_access_trace_mutation_records.py" "$ROOT/test/test_xml_http_request.py" "$ROOT/test/test_access_trace_xml_http_request.py" "$ROOT/test/test_access_trace_values.py" "$ROOT/test/test_access_trace_text.py" "$ROOT/test/test_access_trace_to_string.py" "$ROOT/test/test_access_trace_to_string_tag.py" "$ROOT/test/test_bom_01_navigator.py" "$ROOT/test/test_bom_01_events.py" "$ROOT/test/test_bom_02_related_apps.py" "$ROOT/test/test_bom_02_vibration.py" "$ROOT/test/test_bom_03_legacy_quota.py" "$ROOT/test/test_bom_04_navigator_methods.py" "$ROOT/test/test_bom_05_permission_objects.py" "$ROOT/test/test_bom_06_device_objects.py" "$ROOT/test/test_bom_07_remaining_navigator.py" "$ROOT/test/test_bom_08_observable_when.py" "$ROOT/test/test_bom_09_related_bom.py" "$ROOT/test/test_bom_10_digest.py" "$ROOT/test/test_bom_10_reference.py" "$ROOT/test/test_bom_10_storage.py" "$ROOT/test/test_frame_element_descriptor.py" "$ROOT/test/test_mon_a1_existence_and_structural_queries.py" "$ROOT/test/test_mon_a2_returned_structure_tracing.py" "$ROOT/test/test_mon_a2_parity.py" "$ROOT/test/test_conversion_boundaries.py" "$ROOT/test/test_mon_a3_monitoring.py" "$ROOT/test/test_mon_a4_async_monitoring.py" "$ROOT/test/test_mon_a5_access_locations.py" "$ROOT/test/test_page_installation.py" "$ROOT/test/test_web_constructor_dispatch.py" "$ROOT/test/test_debug_budget.py" "$ROOT/test/test_event_loop_isolation.py" -q )
  ( cd /tmp && "$venv/bin/python" -m pytest "$ROOT/test" )
done

echo "==> WHEELS_OK"
ls -la wheelhouse
