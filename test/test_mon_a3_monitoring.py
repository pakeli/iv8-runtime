"""MON-A3 observations must preserve Chrome behavior and avoid diagnostic reads."""

import hashlib
import json
from pathlib import Path

import pytest

import liv8
from debug_log_capture import begin_debug_capture, operation_lines, read_debug_capture
from liv8._trace_format import format_access_trace


pytestmark = pytest.mark.skipif(not liv8._v8_linked, reason="requires V8")
FIXTURES = Path(__file__).parent / "fixtures" / "mon_a3"
HTML = '<!doctype html><body><div id="first"></div></body>'
BASE = "https://mon-a3.test/"


@pytest.fixture
def page():
    with liv8.Page(mode="debug") as instance:
        instance.load(HTML, BASE)
        instance.eval("""
          const nav = navigator, langs = nav.languages, tags = document.getElementsByTagName("div");
          const element = tags[0], store = localStorage, plugins = nav.plugins, allTags = document.all;
          const symbols = [Symbol.iterator, Symbol.asyncIterator];
        """)
        begin_debug_capture(instance)
        yield instance


def events(instance):
    return read_debug_capture(instance)["events"]


@pytest.mark.parametrize("mode", ["debug", "prod"])
def test_offline_chrome_outcomes_and_native_function_shapes(mode, capsys):
    source = (FIXTURES / "probe.js").read_bytes()
    reference = json.loads((FIXTURES / "chrome.json").read_text(encoding="utf-8"))
    assert reference["sha256"] == hashlib.sha256(source).hexdigest()
    with liv8.Page(mode=mode) as instance:
        instance.load(HTML, BASE)
        assert instance.eval(source.decode(), to_py=True) == reference["result"]
        if mode == "prod":
            assert capsys.readouterr().out == ""


@pytest.mark.parametrize("target,label", [
    ("tags", "HTMLCollection.prototype"), ("allTags", "HTMLAllCollection.prototype"),
    ("plugins", "PluginArray.prototype"), ("nav.mimeTypes", "MimeTypeArray.prototype"),
    ("performance.eventCounts", "EventCounts.prototype"), ("langs", "navigator.languages"),
    ("element.style", "CSSStyleDeclaration.prototype"),
])
def test_sync_iterator_reads_keep_identity_and_record_one_get(page, target, label):
    page.eval(f"const iterTarget = {target}")
    events(page)
    assert page.eval("iterTarget[Symbol.iterator] === Reflect.get(iterTarget, Symbol.iterator)")
    observed = events(page)
    assert len(observed) == 2
    assert len({event["object_id"] for event in observed}) == 1
    for event in observed:
        assert (event["label"], event["operation"], event["member"], event["member_kind"],
                event["outcome"], event["value_summary"]) == (
            label, "get", "Symbol.iterator", "symbol", "returned", "function"
        )


def test_async_iterator_and_for_of_keep_native_protocol(page):
    page.eval("""(async () => {
      const dir = await navigator.storage.getDirectory();
      globalThis.asyncAlias = dir[Symbol.asyncIterator] === dir.entries;
    })()""")
    page.run_until_idle(max_steps=8)
    assert page.eval("asyncAlias")
    records = [record for record in events(page) if record["member"] == "Symbol.asyncIterator"]
    assert [(record["member_kind"], record["value_summary"]) for record in records] == [
        ("symbol", "function")]
    assert page.eval("Array.from(tags)[0] === element")
    assert len([event for event in events(page) if event["member"] == "Symbol.iterator"]) == 1


def test_distinct_symbols_missing_keys_and_text_safety(page):
    page.eval(r"""
      nav[Symbol.iterator]; nav["Symbol.iterator"]; nav[Symbol("Symbol.iterator")];
      nav[Symbol("a\nb")]; nav[Symbol()]; nav[Symbol.asyncIterator]; langs[Symbol.asyncIterator];
    """, name="symbols.js")
    report = read_debug_capture(page)
    assert all(event["resource_name"] == "symbols.js" for event in report["events"])
    assert operation_lines(format_access_trace(report)) == [
        "GET navigator[Symbol.iterator] -> undefined",
        'GET navigator["Symbol.iterator"] -> undefined',
        'GET navigator[Symbol("Symbol.iterator")] -> undefined',
        r'GET navigator[Symbol("a\nb")] -> undefined',
        "GET navigator[Symbol()] -> undefined",
        "GET navigator[Symbol.asyncIterator] -> undefined",
        "GET navigator.languages[Symbol.asyncIterator] -> undefined",
    ]


@pytest.mark.parametrize("target", [
    "nav", "tags", "plugins", "store", "element.attributes", "element.dataset", "window",
])
def test_symbol_miss_never_creates_a_property(page, target):
    page.eval(f"const probeTarget = {target}")
    events(page)
    assert page.eval("probeTarget[Symbol.asyncIterator]") is liv8.JSUndefined
    record, = events(page)
    assert (record["operation"], record["member_kind"], record["resolution"]) == (
        "get_probe", "symbol", "missing")
    assert not page.eval("Object.hasOwn(probeTarget, Symbol.asyncIterator)")
    query, = events(page)
    assert query["member"] == "Symbol.asyncIterator" and query["member_kind"] == "symbol"


def test_user_getters_proxy_traps_and_structural_queries_are_not_replayed(page):
    assert page.eval("""(() => {
      let reads = 0, traps = 0;
      Object.defineProperty(nav, Symbol.iterator, {get() { reads++; return 9; }});
      const forwarded = new Proxy(nav, {get(t, k, r) { traps++; return Reflect.get(t, k, r); }});
      return [Symbol.iterator in nav, Reflect.has(nav, Symbol.iterator), forwarded[Symbol.iterator],
              reads, traps, Reflect.has(langs, Symbol.iterator), Symbol.asyncIterator in langs];
    })()""", to_py=True) == [True, True, 9, 1, 1, True, False]
    has = [event for event in events(page) if event["operation"] == "has"]
    assert [event["return_summary"] for event in has] == ["boolean:true"] * 3 + ["boolean:false"]
    assert all(event["member_kind"] == "symbol" for event in has)
    page.eval("const plain={}; plain[Symbol.iterator]; Symbol.asyncIterator in plain")
    assert events(page) == []


@pytest.mark.parametrize("target,member", [
    ("nav", "userAgent"), ("screen", "width"), ("document", "nodeType"),
    ("history", "length"), ("tags", "length"), ("plugins", "length"),
    ("store", "length"), ("window", "frameElement"), ("window", "innerWidth"),
    ("Object.freeze(langs)", "0"), ("Object.freeze(langs)", "length"),
])
def test_read_only_is_an_attempt_only_and_v8_decides_the_result(page, target, member):
    page.eval(f"const owned = {target}, key = '{member}', before = owned[key];")
    events(page)
    assert page.eval("""(() => {
      let strict = false;
      owned[key] = 23;
      try { (function() { "use strict"; owned[key] = 24; })(); } catch(e) { strict = e instanceof TypeError; }
      return [strict, Reflect.set(owned, key, 25), owned[key] === before];
    })()""", to_py=True) == [True, False, True]
    records = [record for record in events(page) if record["member"] == member]
    attempts = [record for record in records if record["operation"] == "set_attempt"]
    assert [event["value_summary"] for event in attempts] == ["number:23", "number:24", "number:25"]
    assert all(event["resolution"] == "read_only" and event["outcome"] == "attempted"
               for event in attempts)
    assert not any(event["operation"] == "set" for event in records)
    assert len([event for event in records if event["operation"] == "get"]) == 1


def test_shadow_override_and_assignment_diagnostics_do_not_call_getter(page):
    assert page.eval("""(() => {
      let reads = 0, writes = 0;
      Object.defineProperty(nav, "userAgent", {configurable:true, get() { ++reads; throw Error(); }});
      nav.userAgent = {toString() { throw Error("coerced"); }};
      Object.defineProperty(nav, "userAgent", {set(value) { ++writes; }});
      nav.userAgent = 2;
      Object.defineProperty(nav, "userAgent", {value:3, writable:true});
      nav.userAgent = 4;
      return [reads, writes, nav.userAgent];
    })()""", to_py=True) == [0, 1, 4]
    attempts = [event for event in events(page) if event["operation"] == "set_attempt"]
    assert [event["value_summary"] for event in attempts] == ["object"]


@pytest.mark.parametrize("expression,label,member,operation", [
    ("tags.item", "HTMLCollection.prototype", "item", "call"),
    ("allTags.namedItem", "HTMLAllCollection.prototype", "namedItem", "call"),
    ("Object.getOwnPropertyDescriptor(Object.getPrototypeOf(tags), 'length').get",
     "HTMLCollection.prototype", "length", "get"),
    ("performance.eventCounts.entries().next", "EventCounts Iterator", "next", "call"),
    ("console.createTask('job').run", "ConsoleTask", "run", "call"),
    ("Storage.prototype.getItem", "Storage", "getItem", "call"),
    ("Blob.prototype.slice", "Blob", "slice", "call"),
    ("MutationObserver.prototype.disconnect", "MutationObserver", "disconnect", "call"),
])
def test_cached_invalid_callbacks_reject_before_coercion(page, expression, label, member, operation):
    page.eval(f"const method = {expression};")
    page.eval("""const revoked = Proxy.revocable({}, {}); revoked.revoke();
      let touched = 0; const arg = {valueOf(){ ++touched; }, toString(){ ++touched; }};""")
    events(page)
    for invocation in ["method.call({},arg)", "method.apply(revoked.proxy,[arg])"]:
        with pytest.raises(liv8.JSError) as error:
            page.eval(invocation, name="bad-receiver.js")
        assert error.value.name == "TypeError" and error.value.message == "Illegal invocation"
        record, = events(page)
        assert (record["label"], record["member"], record["operation"], record["outcome"]) == (
            label, member, operation, "threw")
        assert record["resource_name"] == "bad-receiver.js"
        assert record["exception_name"] == "TypeError"
        if operation == "call":
            assert record["argument_summaries"] == ["object"]
    assert page.eval("touched") == 0


def test_debug_before_load_after_reload_and_prod_silence(capsys):
    for mode in ("prod", "debug"):
        with liv8.Page(mode=mode) as instance:
            for generation in range(2):
                if generation:
                    instance.load(HTML, BASE)
                assert instance.eval("navigator[Symbol.iterator]; innerWidth=23; true")
                text = capsys.readouterr().out
                if mode == "prod":
                    assert text == ""
                else:
                    assert text.count("GET navigator[Symbol.iterator] -> undefined") == 1
                    assert text.count("SET_ATTEMPT window.innerWidth = 23 [read-only]") == 1


def test_frozen_expansion_rejection_is_not_a_successful_set_or_read_only_property(page):
    page.eval("Object.freeze(langs)")
    events(page)
    assert not page.eval("Reflect.set(langs, 'extra', 8)")
    record, = events(page)
    assert (record["operation"], record["resolution"], record["value_summary"]) == (
        "set_attempt", "rejected", "number:8")


def test_attribute_map_readonly_and_legacy_named_shadowing(page):
    page.eval("element.setAttribute('length', 'still a name'); const attrs=element.attributes")
    events(page)
    assert page.eval("attrs.length=7; attrs.id=9; attrs.length===2 && attrs.id.value==='first'")
    attempts = [record for record in events(page) if record["operation"] == "set_attempt"]
    assert [(record["member"], record["value_summary"]) for record in attempts] == [
        ("length", "number:7"), ("id", "number:9")]


def test_symbol_override_is_not_replaced_by_tracing(page):
    assert page.eval("""(() => {
      const replacement = function* () { yield 81; };
      const original = plugins[Symbol.iterator];
      const second = nav.mimeTypes[Symbol.iterator];
      Object.defineProperty(plugins, Symbol.iterator, {value:replacement, configurable:true});
      const result = [...plugins];
      delete plugins[Symbol.iterator];
      return [result[0], plugins[Symbol.iterator] === original, second === Array.prototype.values];
    })()""", to_py=True) == [81, True, True]
    records = [record for record in events(page) if record["member"] == "Symbol.iterator"]
    assert [record["operation"] for record in records] == ["get", "get", "define_property", "get"]
    assert all(record["member_kind"] == "symbol" for record in records)


def test_protocol_symbol_keys_are_intrinsic_and_not_description_based(page):
    page.eval("""(() => {
      const saved = Symbol;
      try {
        globalThis.Symbol = {};
        nav[saved.species]; nav[saved.matchAll]; nav[saved("Symbol.matchAll")];
        nav[saved.dispose]; nav[saved.asyncDispose];
      } finally {globalThis.Symbol = saved;}
    })()""")
    assert [event["member"] for event in events(page) if event.get("member_kind") == "symbol"] == [
        "Symbol.species", "Symbol.matchAll", "Symbol(Symbol.matchAll)", "Symbol.dispose", "Symbol.asyncDispose"
    ]


def test_debug_global_observer_leaves_declarations_and_accessors_alone(page):
    assert page.eval("""var globalNumber = 1; function getGlobalNumber() { return globalNumber; }
      let setterCalls = 0;
      Object.defineProperty(window, "ordinarySetter", {configurable:true,
          get() { throw new Error("should not be read"); }, set() { ++setterCalls; }});
      ordinarySetter = 5; window.ordinarySetter = 6;
      globalNumber = 7; getGlobalNumber() === 7 && setterCalls === 2;
    """)
    assert not [record for record in events(page) if record["operation"] == "set_attempt"]


@pytest.mark.parametrize("target", ["tags", "plugins"])
def test_iterator_shadowing_never_mutates_the_defining_prototype(page, target):
    assert page.eval(f"""(() => {{
      const value = {target}, proto = Object.getPrototypeOf(value);
      const original = proto[Symbol.iterator], replacement = function* () {{ yield 7; }};
      value[Symbol.iterator] = replacement;
      const shadowed = Object.hasOwn(value, Symbol.iterator) && [...value][0] === 7;
      delete value[Symbol.iterator];
      return shadowed && value[Symbol.iterator] === original && proto[Symbol.iterator] === original;
    }})()""")
    assert not [record for record in events(page) if record["operation"] == "set_attempt"]


def test_readonly_diagnostics_stop_at_proxy_prototypes(page):
    assert page.eval("""(() => {
      const touches = [];
      const custom = new Proxy({}, {
        set() { touches.push("set"); return true; },
        has() { touches.push("has"); return false; },
        getOwnPropertyDescriptor() { touches.push("descriptor"); },
        get() { touches.push("get"); }
      });
      Object.setPrototypeOf(nav, custom);
      nav.userAgent = 5;
      nav[Symbol.iterator];
      return touches;
    })()""", to_py=True) == ["set", "get"]
    assert not [record for record in events(page)
                if record["operation"] in ("set_attempt", "get_probe")]
