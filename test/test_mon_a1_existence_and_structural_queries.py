"""MON-A1: existence (`in` / has) and structural reflection tracing in debug mode."""

import json

import pytest

from debug_log_capture import begin_debug_capture, operation_lines, read_debug_capture
import liv8


pytestmark = pytest.mark.skipif(
    not getattr(liv8, "_v8_linked", False), reason="requires a V8-linked build"
)

BASE = "https://mon-a1.test/"
HTML = (
    '<html><body>'
    '<form id="loginForm"><input name="username"></form>'
    '<div id="hero" data-token="abc">hello</div>'
    '</body></html>'
)

WRAPPED_BUILTINS = [
    ("Object", "getOwnPropertyDescriptor", 2),
    ("Object", "getOwnPropertyDescriptors", 1),
    ("Object", "getOwnPropertyNames", 1),
    ("Object", "getOwnPropertySymbols", 1),
    ("Object", "keys", 1),
    ("Object", "defineProperty", 3),
    ("Object", "hasOwn", 2),
    ("Object.prototype", "hasOwnProperty", 1),
    ("Reflect", "has", 2),
    ("Reflect", "getOwnPropertyDescriptor", 2),
    ("Reflect", "ownKeys", 1),
    ("Reflect", "defineProperty", 3),
    ("Reflect", "deleteProperty", 2),
]


def _protocol(page, request_id, method, **parameters):
    frames = [
        json.loads(message)
        for message in page._native.devtools_dispatch(
            json.dumps({"id": request_id, "method": method, "params": parameters})
        )
    ]
    (response,) = [frame for frame in frames if frame.get("id") == request_id]
    assert "error" not in response, response
    return response["result"], frames


def test_in_operator_traces_host_instances_collections_plugins_and_storage(capsys):
    with liv8.Page({"pdfViewerEnabled": True}, mode="debug") as page:
        page.load(HTML, BASE)
        capsys.readouterr()
        result = json.loads(
            page.eval(
                """JSON.stringify((() => {
                  const form = document.getElementById('loginForm');
                  const hero = document.getElementById('hero');
                  const divs = document.getElementsByTagName('div');
                  return [
                    'userAgent' in navigator,
                    'missingNavProp' in navigator,
                    'querySelector' in document,
                    'username' in form,
                    'missingControl' in form,
                    'token' in hero.dataset,
                    'missingData' in hero.dataset,
                    'id' in hero.attributes,
                    0 in hero.attributes,
                    9 in hero.attributes,
                    0 in divs,
                    9 in divs,
                    'hero' in divs,
                    'missingDiv' in divs,
                    'hero' in document.all,
                    0 in navigator.plugins,
                    99 in navigator.plugins,
                    'PDF Viewer' in navigator.plugins,
                    'item' in navigator.plugins,
                    'missingPlugin' in navigator.plugins,
                    'getItem' in localStorage,
                    'missingStorage' in localStorage,
                    'escape' in CSS,
                    'missingCss' in CSS,
                    'color' in hero.style,
                    'missingStyleProp' in hero.style,
                  ];
                })())"""
            )
        )
        assert result == [
            True, False,
            True,
            True, False,
            True, False,
            True, True, False,
            True, False, True, False, True,
            True, False, True, True, False,
            True, False,
            True, False,
            True, False,
        ]
        out = operation_lines(capsys.readouterr().out)
        for expected in (
            "HAS navigator.userAgent -> true",
            "HAS navigator.missingNavProp -> false",
            "HAS document.querySelector -> true",
            "HAS form.username -> true",
            "HAS form.missingControl -> false",
            "HAS DOMStringMap.token -> true",
            "HAS DOMStringMap.missingData -> false",
            "HAS NamedNodeMap.id -> true",
            'HAS NamedNodeMap["0"] -> true',
            'HAS NamedNodeMap["9"] -> false',
            'HAS HTMLCollection["0"] -> true',
            'HAS HTMLCollection["9"] -> false',
            "HAS HTMLCollection.hero -> true",
            "HAS HTMLCollection.missingDiv -> false",
            "HAS HTMLAllCollection.hero -> true",
            'HAS PluginArray["0"] -> true',
            'HAS PluginArray["99"] -> false',
            'HAS PluginArray["PDF Viewer"] -> true',
            "HAS PluginArray.item -> true",
            "HAS PluginArray.missingPlugin -> false",
            "HAS storage.getItem -> true",
            "HAS storage.missingStorage -> false",
            "HAS CSS.escape -> true",
            "HAS CSS.missingCss -> false",
            "HAS CSSStyleDeclaration.color -> true",
            "HAS CSSStyleDeclaration.missingStyleProp -> false",
        ):
            assert expected in out, (expected, out)


def test_in_operator_never_invokes_getters_and_assignments_emit_no_spurious_has():
    with liv8.Page() as page:
        page.load(HTML, BASE)
        page.eval(
            """
            globalThis.getterRuns = 0;
            Object.defineProperty(navigator, 'throwingBomb', {
              get() { getterRuns++; throw new Error('getter must not run'); },
              configurable: true,
            });
            globalThis.heroEl = document.getElementById('hero');
            globalThis.divList = document.getElementsByTagName('div');
            """
        )
        begin_debug_capture(page)
        assert page.eval("'throwingBomb' in navigator && getterRuns === 0") is True
        events = read_debug_capture(page)["events"]
        assert [
            (e["object_type"], e["member"], e["operation"], e.get("return_summary"))
            for e in events
        ] == [
            ("window", "navigator", "get", None),
            ("navigator", "throwingBomb", "has", "boolean:true"),
        ]

        # Assignments creating own properties must not trigger false-positive `has`.
        page.eval(
            """
            navigator.customAssigned = 1;
            heroEl.customAssigned = 2;
            localStorage.customAssigned = 3;
            divList[42] = 4;
            window.customGlobalAssigned = 5;
            """
        )
        assign_events = read_debug_capture(page)["events"]
        assert not [e for e in assign_events if e["operation"] == "has"], assign_events
        # An immediately following `in` check on the newly assigned own property IS recorded.
        assert page.eval("'customAssigned' in navigator") is True
        after_events = read_debug_capture(page)["events"]
        assert ("navigator", "customAssigned", "has", "boolean:true") in [
            (e["object_type"], e["member"], e["operation"], e.get("return_summary"))
            for e in after_events
        ]


def test_non_host_object_structural_and_definition_queries_in_debug_mode(capsys):
    with liv8.Page(mode="debug") as page:
        # Cache query functions BEFORE load() to prove eager debug installation.
        page.eval(
            """
            globalThis.earlyCached = {
              desc: Object.getOwnPropertyDescriptor,
              descs: Object.getOwnPropertyDescriptors,
              names: Object.getOwnPropertyNames,
              syms: Object.getOwnPropertySymbols,
              keys: Object.keys,
              def: Object.defineProperty,
              hasOwn: Object.hasOwn,
              rHas: Reflect.has,
              rDesc: Reflect.getOwnPropertyDescriptor,
              rKeys: Reflect.ownKeys,
              rDef: Reflect.defineProperty,
              rDel: Reflect.deleteProperty,
            };
            """
        )
        capsys.readouterr()
        result = json.loads(
            page.eval(
                """JSON.stringify((() => {
                  const a = earlyCached.rHas(window, 'frameElement');
                  const b = earlyCached.rHas(window, 'OffscreenCanvas');
                  const c = earlyCached.hasOwn(Navigator.prototype, 'userAgent');
                  const d = Navigator.prototype.hasOwnProperty('missingMember');
                  const e = earlyCached.desc(window, 'frameElement');
                  const f = earlyCached.rDesc(Navigator.prototype, 'userAgent');
                  const g = earlyCached.desc(Node, 'ELEMENT_NODE');
                  const allNav = earlyCached.descs(Navigator.prototype);
                  const navNames = earlyCached.names(Navigator.prototype);
                  const navSyms = earlyCached.syms(Navigator.prototype);
                  const storageKeys = earlyCached.rKeys(Storage.prototype);
                  const winKeys = earlyCached.keys(window);
                  earlyCached.def(window, 'frameElement', {value: 'replaced', configurable: true});
                  let topThrew = false;
                  try {
                    earlyCached.def(window, 'top', {value: 1});
                  } catch (err) {
                    topThrew = err instanceof TypeError;
                  }
                  const deleted = earlyCached.rDel(window, 'frameElement');
                  return {
                    a, b, c, d,
                    hasFrameGetter: typeof e.get === 'function',
                    hasUaGetter: typeof f.get === 'function',
                    elementNode: g.value,
                    hasLanguageDesc: 'language' in allNav,
                    hasUaName: navNames.includes('userAgent'),
                    symCount: navSyms.length,
                    hasGetItem: storageKeys.includes('getItem'),
                    winKeysArray: Array.isArray(winKeys),
                    topThrew,
                    deleted,
                  };
                })())"""
            )
        )
        assert result == {
            "a": True,
            "b": False,
            "c": True,
            "d": False,
            "hasFrameGetter": True,
            "hasUaGetter": True,
            "elementNode": 1,
            "hasLanguageDesc": True,
            "hasUaName": True,
            "symCount": 1,
            "hasGetItem": True,
            "winKeysArray": True,
            "topThrew": True,
            "deleted": True,
        }
        out = capsys.readouterr().out
        lines = operation_lines(out)
        for expected in (
            "HAS window.frameElement -> true",
            "HAS window.OffscreenCanvas -> false",
            "HAS Navigator.prototype.userAgent -> true",
            "HAS Navigator.prototype.missingMember -> false",
            "DESCRIBE window.frameElement -> <Object>",
            "DESCRIBE Navigator.prototype.userAgent -> <Object>",
            "DESCRIBE Node.ELEMENT_NODE -> <Object>",
            'DESCRIBE Navigator.prototype["*"] -> <Object>',
            "KEYS Navigator.prototype -> <Array>",
            "KEYS Storage.prototype -> <Array>",
            "KEYS window -> <Array>",
            "DEFINE window.frameElement",
            "DELETE window.frameElement -> true",
        ):
            assert expected in lines, (expected, lines)
        assert any(line.startswith("DEFINE window.top !! TypeError:") for line in lines), lines
        # Bulk Object.getOwnPropertyDescriptors(Navigator.prototype) must not spam
        # underlying native data property GETs for constructor / Symbol.toStringTag.
        assert "GET Navigator.prototype[Symbol.toStringTag] -> \"Navigator\"" not in lines


def test_plain_objects_intrinsics_and_proxies_do_not_emit_false_or_duplicate_events(capsys):
    with liv8.Page(mode="debug") as page:
        page.load(HTML, BASE)
        page.eval(
            "globalThis.heroStyle = document.getElementById('hero').style;"
            "globalThis.navRef = navigator;"
        )
        capsys.readouterr()

        # Plain JS objects and language intrinsics must stay completely silent.
        page.eval(
            """
            (() => {
              const plain = {x: 1};
              'x' in plain;
              Reflect.has(plain, 'x');
              Object.hasOwn(plain, 'x');
              plain.hasOwnProperty('x');
              Object.getOwnPropertyDescriptor(plain, 'x');
              Reflect.getOwnPropertyDescriptor(plain, 'x');
              Object.getOwnPropertyDescriptors(plain);
              Object.keys(plain);
              Object.getOwnPropertyNames(plain);
              Object.getOwnPropertySymbols(plain);
              Reflect.ownKeys(plain);
              Object.defineProperty(plain, 'y', {value: 2, configurable: true});
              Reflect.defineProperty(plain, 'z', {value: 3, configurable: true});
              Reflect.deleteProperty(plain, 'z');
              Object.getOwnPropertyDescriptor(Object.prototype, 'toString');
              Object.getOwnPropertyDescriptor(Array.prototype, 'map');
            })();
            """
        )
        assert capsys.readouterr().out == ""

        # Intercepting user Proxy must never be unwrapped before its traps execute.
        page.eval(
            """
            (() => {
              const shortProxy = new Proxy(navRef, {
                has() { return false; },
                getOwnPropertyDescriptor() { return undefined; },
                ownKeys() { throw new RangeError('trap aborted'); },
              });
              'userAgent' in shortProxy;
              Reflect.has(shortProxy, 'userAgent');
              Object.getOwnPropertyDescriptor(shortProxy, 'userAgent');
              try { Reflect.ownKeys(shortProxy); } catch (_) {}
            })();
            """
        )
        assert capsys.readouterr().out == ""

        # Transparent forwarding user Proxy must record the underlying native target once.
        page.eval(
            """
            (() => {
              const fwdProxy = new Proxy(navRef, {});
              Reflect.has(fwdProxy, 'userAgent');
              Reflect.ownKeys(fwdProxy);
            })();
            """
        )
        assert operation_lines(capsys.readouterr().out) == [
            "HAS navigator.userAgent -> true",
            "KEYS navigator -> <Array>",
        ]

        # CSSStyleDeclaration runtime Proxy must emit exactly one event per query, not two.
        page.eval(
            """
            Reflect.has(heroStyle, 'color');
            Object.getOwnPropertyDescriptor(heroStyle, 'color');
            Reflect.ownKeys(heroStyle);
            """
        )
        style_lines = [
            line for line in operation_lines(capsys.readouterr().out)
            if "CSSStyleDeclaration" in line
        ]
        assert style_lines == [
            "HAS CSSStyleDeclaration.color -> true",
            "DESCRIBE CSSStyleDeclaration.color -> undefined",
            "KEYS CSSStyleDeclaration -> <Array>",
        ]


def test_prod_preserves_pristine_builtins_and_debug_matches_function_metadata(capsys):
    shape_probe = (
        "JSON.stringify(["
        + ",".join(
            f"[{json.dumps(holder)}, {json.dumps(name)}, {length}, {holder}[{json.dumps(name)}], "
            f"Object.getOwnPropertyDescriptor({holder}, {json.dumps(name)})]"
            for holder, name, length in WRAPPED_BUILTINS
        )
        + """].map(([holder, name, expectedLen, fn, desc]) => {
            let constructThrew = false;
            try { Reflect.construct(fn, []); } catch (e) { constructThrew = e instanceof TypeError; }
            return {
              holder, name,
              actualName: fn.name,
              length: fn.length,
              expectedLen,
              source: Function.prototype.toString.call(fn),
              ownProto: Object.hasOwn(fn, 'prototype'),
              protoIsFn: Object.getPrototypeOf(fn) === Function.prototype,
              writable: desc.writable,
              enumerable: desc.enumerable,
              configurable: desc.configurable,
              constructThrew,
            };
          }))"""
    )

    with liv8.Page(mode="prod") as prod_page, liv8.Page(mode="debug") as debug_page:
        prod_shapes = json.loads(prod_page.eval(shape_probe))
        debug_shapes = json.loads(debug_page.eval(shape_probe))
        capsys.readouterr()
        assert debug_shapes == prod_shapes
        for row in debug_shapes:
            assert row["actualName"] == row["name"]
            assert row["length"] == row["expectedLen"]
            assert row["source"] == f"function {row['name']}() {{ [native code] }}"
            assert row["ownProto"] is False
            assert row["protoIsFn"] is True
            assert (row["writable"], row["enumerable"], row["configurable"]) == (True, False, True)
            assert row["constructThrew"] is True

        # Inspector check on prod_page: zero Proxy subtype on any wrapped builtin.
        assert prod_page._native.devtools_enable()
        _protocol(prod_page, 1, "Runtime.disable")
        _, frames = _protocol(prod_page, 2, "Runtime.enable")
        (ctx_id,) = [
            f["params"]["context"]["id"]
            for f in frames
            if f.get("method") == "Runtime.executionContextCreated"
        ]
        for idx, (holder, name, _) in enumerate(WRAPPED_BUILTINS):
            res, _ = _protocol(
                prod_page,
                10 + idx,
                "Runtime.evaluate",
                expression=f"{holder}.{name}",
                contextId=ctx_id,
            )
            remote = res["result"]
            assert remote["type"] == "function"
            assert "subtype" not in remote
        assert capsys.readouterr().out == ""
