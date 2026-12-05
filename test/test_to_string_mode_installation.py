"""Only debug Pages install the two Inspector-visible toString observers."""

import json

import pytest

import liv8


pytestmark = pytest.mark.skipif(not getattr(liv8, "_v8_linked", False), reason="requires V8")
BASE = "https://to-string-mode.test/"
APIS = ("Function.prototype.toString", "Object.prototype.toString")
NATIVE_SOURCE = "function toString() { [native code] }"


def protocol(page, request_id, method, **parameters):
    frames = [json.loads(message) for message in page._native.devtools_dispatch(
        json.dumps({"id": request_id, "method": method, "params": parameters}))]
    response, = [frame for frame in frames if frame.get("id") == request_id]
    assert "error" not in response, response
    return response["result"], frames


def inspect_stringifiers(page):
    # Talk to the in-process Inspector directly; no HTTP server or socket.
    assert page._native.devtools_enable()
    protocol(page, 1, "Runtime.disable")
    _, frames = protocol(page, 2, "Runtime.enable")
    context_id, = [frame["params"]["context"]["id"] for frame in frames
                   if frame.get("method") == "Runtime.executionContextCreated"]
    inspected = {}
    for index, expression in enumerate(APIS):
        result, _ = protocol(page, 3 + index * 2, "Runtime.evaluate",
                             expression=expression, contextId=context_id)
        remote = result["result"]
        properties, _ = protocol(page, 4 + index * 2, "Runtime.getProperties",
                                 objectId=remote["objectId"], ownProperties=True)
        inspected[expression] = (remote, {
            entry["name"] for entry in properties.get("internalProperties", [])})
    assert page._devtools is None
    return inspected


def assert_inspector_kind(inspected, debug):
    for remote, internal_names in inspected.values():
        assert remote["className"] == "Function"
        if debug:
            assert remote["subtype"] == "proxy"
            assert remote["description"] == "Proxy(Function)"
            assert {"[[Target]]", "[[Handler]]", "[[IsRevoked]]"} <= internal_names
        else:
            assert remote["type"] == "function"
            assert "subtype" not in remote
            assert remote["description"] == NATIVE_SOURCE
            assert not {"[[Target]]", "[[Handler]]", "[[IsRevoked]]"} & internal_names


@pytest.mark.parametrize("options", [{}, {"mode": "prod"}, {"mode": "debug"}],
                         ids=["default", "prod", "debug"])
@pytest.mark.parametrize("loads", [0, 1, 2], ids=["before-load", "loaded", "reloaded"])
def test_inspector_sees_original_functions_only_in_prod(capsys, options, loads):
    debug = options.get("mode") == "debug"
    with liv8.Page(**options) as page:
        for unused_generation in range(loads):
            page.load("<html></html>", BASE)
        capsys.readouterr()
        assert_inspector_kind(inspect_stringifiers(page), debug)
        result = page.eval("""JSON.stringify([
            Function.prototype.toString, Object.prototype.toString
        ].map(method => ({
            type: typeof method, name: method.name, length: method.length,
            source: Function.prototype.toString.call(method),
            ownPrototype: Object.hasOwn(method, 'prototype'),
            ownKeys: Reflect.ownKeys(method),
            parentIsFunctionPrototype: Object.getPrototypeOf(method) === Function.prototype
        })))""")
        assert json.loads(result) == [{
            "type": "function", "name": "toString", "length": 0,
            "source": NATIVE_SOURCE, "ownPrototype": False,
            "ownKeys": ["length", "name"], "parentIsFunctionPrototype": True,
        }] * 2
        assert page.eval("Object.prototype.toString.call(document)") == "[object HTMLDocument]"
        output = capsys.readouterr().out
        if debug:
            assert output.count("CALL Function.prototype.toString.call(<Function>)") == 2
            assert 'CALL Object.prototype.toString.call(<HTMLDocument>) -> "[object HTMLDocument]"' in output
        else:
            assert output == ""


def test_debug_observers_do_not_modify_a_separate_prod_page(capsys):
    with liv8.Page() as prod_page:
        prod_page.eval("globalThis.savedFunction=Function.prototype.toString;"
                       "globalThis.savedObject=Object.prototype.toString")
        with liv8.Page(mode="debug") as debug_page:
            debug_page.load("<script>Object.prototype.toString.call(null)</script>", BASE)
            assert 'CALL Object.prototype.toString.call(null) -> "[object Null]"' in capsys.readouterr().out
            assert_inspector_kind(inspect_stringifiers(debug_page), True)
            assert_inspector_kind(inspect_stringifiers(prod_page), False)
            assert prod_page.eval("savedFunction===Function.prototype.toString && "
                                  "savedObject===Object.prototype.toString")
            assert prod_page.eval("Object.prototype.toString.call(undefined)") == "[object Undefined]"
            assert capsys.readouterr().out == ""


def test_repeated_debug_enable_preserves_cached_observers_and_user_replacements(capsys):
    with liv8.Page(mode="debug") as page:
        page.eval("""globalThis.cachedFunction=Function.prototype.toString;
            globalThis.cachedObject=Object.prototype.toString;
            globalThis.userFunction=function UserFunctionString(){return 'user function';};
            globalThis.userObject=function UserObjectString(){return 'user object';};
            Function.prototype.toString=userFunction;
            Object.prototype.toString=userObject;""")
        capsys.readouterr()
        # This private reset is used by instrumentation tests, not a public mode switch.
        page._native._set_debug_logging(True)
        assert page.eval("Function.prototype.toString===userFunction && "
                         "Object.prototype.toString===userObject")
        assert page.eval("(function(){}).toString()") == "user function"
        assert page.eval("({}).toString()") == "user object"
        assert capsys.readouterr().out == ""
        assert page.eval("cachedFunction.call(function Cached(){})") == "function Cached(){}"
        assert page.eval("cachedObject.call(null)") == "[object Null]"
        output = capsys.readouterr().out
        assert output.count("CALL Function.prototype.toString.call(<Function>)") == 1
        assert output.count("CALL Object.prototype.toString.call(null)") == 1
        page.load("<html></html>", BASE)
        capsys.readouterr()
        assert_inspector_kind(inspect_stringifiers(page), True)
        assert page.eval("Function.prototype.toString.toString()") == NATIVE_SOURCE


def test_aliases_cached_in_prod_are_not_retroactively_replaced_by_private_enable(capsys):
    with liv8.Page(mode="prod") as page:
        page.eval("globalThis.originalFunction=Function.prototype.toString;"
                  "globalThis.originalObject=Object.prototype.toString")
        page._native._set_debug_logging(True)
        assert page.eval("originalFunction!==Function.prototype.toString && "
                         "originalObject!==Object.prototype.toString")
        assert page.eval("originalFunction.call(function Original(){})") == "function Original(){}"
        assert page.eval("originalObject.call(null)") == "[object Null]"
        # A previously saved V8 builtin keeps its identity and cannot gain a Proxy trap.
        entries = page._native._drain_debug_log()["events"]
        assert not [event for event in entries if event["operation"] == "call"
                    and event["label"] in ("Function.prototype", "Object.prototype")]
        assert capsys.readouterr().out == ""
