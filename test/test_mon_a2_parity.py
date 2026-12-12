"""Chrome reference and cross-mode regression checks for returned structures."""

import hashlib
import json
from pathlib import Path

import pytest

import liv8
from debug_log_capture import begin_debug_capture, read_debug_capture


pytestmark = pytest.mark.skipif(not liv8._v8_linked, reason="requires V8")
PROBE = Path(__file__).parent / "fixtures" / "mon_a2_parity.js"
BASE = "https://parity.test/start"


@pytest.fixture(params=["prod", "debug"])
def page(request):
    with liv8.Page(mode=request.param) as instance:
        instance.load("<!doctype html><body></body>", BASE)
        yield instance


def test_matches_native_chrome(page):
    reference = json.loads(PROBE.with_suffix(".json").read_text(encoding="utf-8"))
    assert hashlib.sha256(PROBE.read_bytes()).hexdigest() == reference["sha256"]
    assert page.eval(PROBE.read_text(encoding="utf-8"), to_py=True) == reference["result"]


@pytest.mark.parametrize("method", ["pushState", "replaceState"])
def test_history_graph_getters_and_shared_references(page, method):
    page.eval(f"globalThis.update = history.{method}.bind(history)")
    assert page.eval("""(() => {
      const log = [], langs = navigator.languages, child = {n: 0};
      const rect = new DOMRect().toJSON();
      Object.defineProperty(rect, "x", {get() { log.push("x"); return this === rect; }});
      const state = {
        get languages() { log.push('first'); child.n++; return langs; },
        rect, child, map: new Map([[langs, child]]), set: new Set([child, langs]),
        get last() { log.push('last'); return this === state; }
      };
      Object.defineProperty(state, "hidden", {value: () => 1});
      state[Symbol()] = () => 1;
      state.self = state;
      state.map.set(state, state.map);
      update(state, "", "/ok");
      const saved = history.state;
      return [log, saved.rect.x, saved.last, saved.child.n, saved.self === saved,
              saved.map.get(saved.languages) === saved.child, saved.set.has(saved.child),
              saved.set.has(saved.languages), saved.map.get(saved) === saved.map,
              Object.hasOwn(saved,"hidden"), location.pathname];
    })()""", to_py=True) == [
        ["first", "x", "last"], True, True, 1, True, True, True, True, True, False, "/ok"
    ]
    assert page.eval("""(() => {
      update(new Map([["x", navigator.languages]]), "");
      return history.state.get("x")[0] === navigator.languages[0];
    })()""")


@pytest.mark.parametrize("method", ["pushState", "replaceState"])
def test_history_failure_is_atomic_and_preserves_user_throw(page, method):
    page.eval(f"globalThis.update = history.{method}.bind(history)")
    assert page.eval("""(() => {
      const langs = navigator.languages, sentinel = {}, errors = [];
      let reads = 0;
      for (const bad of [[1].values(), new Set().values(), (function*(){})(),
                         new Proxy(langs, {}), document.body, () => 0, Symbol()]) {
        try { update({langs, bad, get later() { ++reads; }}, "", "/bad"); }
        catch (error) { errors.push(error.name); }
      }
      try { update({langs, get x() { throw sentinel; }}, "", "/bad"); }
      catch (error) { errors.push(error === sentinel); }
      return [errors, reads, history.state, history.length, location.href];
    })()""", to_py=True) == [["DataCloneError"] * 7 + [True], 0, None, 1, BASE]


def test_history_preserves_v8_leaf_types_and_sparse_arrays(page):
    assert page.eval("""(() => {
      const bytes = new Uint8Array([9, 8]), sparse = new Array(7);
      sparse[4] = navigator.languages;
      history.pushState({bytes, buffer:bytes.buffer, sparse, date:new Date(123),
                         pattern:/abc/i, error:new TypeError('message')}, '');
      bytes[0] = 0;
      const s = history.state;
      return [s.bytes[0], s.buffer === s.bytes.buffer, s.sparse.length, 0 in s.sparse,
              s.sparse[4][0] === navigator.languages[0], +s.date, s.pattern.test('ABC'),
              s.error.name, s.error.message];
    })()""", to_py=True) == [9, True, 7, False, True, 123, True, "TypeError", "message"]


def test_public_receiver_for_clone_detail_message_and_conversion(page):
    source = """(() => {
      const list = navigator.languages, rect = new DOMRect().toJSON(), calls = [];
      Object.defineProperty(list, 0, {get() { return this === list; }});
      Object.defineProperty(rect, 'x', {get() { calls.push(this === rect); return calls.length; }});
      const clone = structuredClone(rect);
      const mark = performance.mark('example', {detail: rect});
      window.postMessage(rect, '*');
      return [list[0], clone.x, mark.detail.x, rect, calls, list];
    })()"""
    for delayed in (False, True):
        value = page.eval(source, to_py=not delayed)
        result = value.to_py() if delayed else value
        assert result[:3] == [True, 1, 2]
        assert result[3]["x"] == 4
        assert result[4] == [True] * 4
        assert result[5][0] is True


def test_clone_creates_own_properties_and_skips_deleted_keys(page):
    assert page.eval("""(() => {
      let calls = 0;
      const source = {get a() {delete this.b; return 1;}, b:2, blocked:3, [Symbol()]:4};
      Object.defineProperty(Object.prototype, 'blocked', {
        configurable:true, set() {++calls;}
      });
      try {
        const copy = structuredClone(source);
        return [calls, copy.blocked, Reflect.ownKeys(copy)];
      } finally {delete Object.prototype.blocked;}
    })()""", to_py=True) == [0, 3, ["a", "blocked"]]


def test_vibrate_array_overload_keeps_receiver_and_dynamic_length(page):
    assert page.eval("""(() => {
      const list = navigator.getGamepads(), calls = [];
      Object.defineProperty(list, Symbol.iterator, {get() {throw Error('iterator');}});
      Object.defineProperty(list, 0, {get() { calls.push(this === list); list.length=1; return 1; }});
      Object.defineProperty(list, 1, {configurable:true, get() {throw Error("extra");}});
      return [navigator.vibrate(list), calls];
    })()""", to_py=True) == [False, [True]]


def test_has_own_property_keeps_receiver_and_trace_metadata():
    with liv8.Page(mode="debug") as instance:
        begin_debug_capture(instance)
        assert instance.eval("""(() => {
          const owns = Object.prototype.hasOwnProperty;
          const stored = navigator.languages;
          return [owns.call(stored, "0"), owns.call(stored, "length"), owns.call("abc", 0)];
        })()""", to_py=True) == [True, True, True]
        events = [event for event in read_debug_capture(instance)["events"]
                  if event["operation"] == "has"]
        assert [(event["member"], event["return_summary"])
                for event in events] == [("0", "boolean:true"), ("length", "boolean:true")]


def test_structure_identities_follow_gc_and_survive_log_drains():
    with liv8.Page(mode="debug") as instance:
        begin_debug_capture(instance)
        native = instance._native
        native.collect_garbage_for_testing()
        baseline = native.traced_structure_count()
        instance.eval("globalThis.saved = navigator.languages; saved[0]")
        first = read_debug_capture(instance)["events"][-1]
        assert first["label"] == "navigator.languages"
        for _ in range(3):
            instance.eval("""for (let index=0; index<250; ++index) {
              navigator.languages[0]; performance.toJSON().timing;
            } saved[0]""")
            events = read_debug_capture(instance)["events"]
            assert events[-1]["object_id"] == first["object_id"]
            native.collect_garbage_for_testing()
            assert native.traced_structure_count() == baseline + 1
        instance.eval("saved = null")
        native.collect_garbage_for_testing()
        assert native.traced_structure_count() == baseline
        instance.eval("navigator.languages[0]")
        assert read_debug_capture(instance)["events"][-1]["object_id"] != first["object_id"]
        instance.load("<body></body>", BASE)
        native.collect_garbage_for_testing()
        assert native.traced_structure_count() == baseline


def test_history_depth_follows_v8_and_keeps_deep_aliases(page):
    assert page.eval("""(() => {
      const langs = navigator.languages;
      let value = langs;
      for (let index = 0; index < 525; ++index) value = {child: value};
      history.pushState({value, langs}, '');
      let current = history.state.value;
      for (let index = 0; index < 525; ++index) current = current.child;
      return current === history.state.langs;
    })()""")
    with pytest.raises(liv8.JSError) as error:
        page.eval("let value = 1; for(let i=0;i<525;++i) value={value}; structuredClone(value)")
    assert error.value.name == "RangeError"


def test_history_error_causes_preserve_fields_cycles_and_identity(page):
    assert page.eval("""(() => {
      const langs = navigator.languages;
      const err = new TypeError("problem", {cause:langs});
      const nested = new Error("wrapped", {cause:err});
      const cyclic = new Error();
      cyclic.cause = cyclic;
      const original = err.stack;
      history.replaceState({nested, langs, err, cyclic}, "");
      const saved = history.state;
      return [saved.err instanceof TypeError, saved.err.message, saved.err.stack === original,
              saved.nested.cause === saved.err, saved.err.cause === saved.langs,
              saved.cyclic.cause === saved.cyclic, Object.hasOwn(saved.cyclic, "message"),
              err.cause === langs, saved.langs !== langs];
    })()""", to_py=True) == [True, "problem", True, True, True, True, False, True, True]


def test_history_does_not_invoke_error_cause_accessor(page):
    assert page.eval("""(() => {
      const err = new Error("problem");
      let reads = 0;
      Object.defineProperty(err, 'cause', {get() { ++reads; return navigator.languages; }});
      history.replaceState({err, langs:navigator.languages}, "");
      return [reads, Object.hasOwn(history.state.err, "cause")];
    })()""", to_py=True) == [0, False]


def test_history_buffer_snapshot_and_detach_failures(page):
    assert page.eval("""(() => {
      const buffer = new ArrayBuffer(4, {maxByteLength: 10});
      const dynamic = new Uint8Array(buffer), fixed = new Uint8Array(buffer, 0, 4);
      dynamic[0] = 9;
      const order = [], err = new Error();
      Object.defineProperty(err, "stack", {get() {order.push("stack"); return "s";}});
      history.pushState({langs:navigator.languages, dynamic, buffer, fixed, err,
        get later() { order.push("later"); dynamic[0] = 4; return 1; }}, "");
      const saved = history.state;
      saved.buffer.resize(8);
      const detached = new ArrayBuffer(1);
      detached.transfer();
      let failure = "";
      try { history.replaceState({detached}, ""); } catch (error) { failure = error.name; }
      return [saved.dynamic.buffer === saved.buffer, saved.fixed.buffer === saved.buffer,
              saved.dynamic.length, saved.fixed.length, saved.fixed[0], dynamic[0],
              saved.buffer.maxByteLength, failure, saved === history.state, order];
    })()""", to_py=True) == [
        True, True, 8, 4, 9, 4, 10, "DataCloneError", True, ["stack", "later"]
    ]
