"""Native Plugin interface shape without inventing plugin collection instances."""

import hashlib
import json
from pathlib import Path

import pytest

import liv8


pytestmark = pytest.mark.skipif(not getattr(liv8, "_v8_linked", False), reason="requires V8")
FIXTURES = Path(__file__).resolve().parent / "fixtures" / "plugin_interface"
BASE = "https://plugin-interface.test/"
PROJECTION = (
    "interface", "invalid_receivers", "constructor_arguments",
    "invalid_receiver_side_effects", "iterator",
)


@pytest.fixture(scope="module")
def browser_reference():
    source = (FIXTURES / "probe.js").read_bytes()
    reference = json.loads((FIXTURES / "chrome.json").read_text(encoding="utf-8"))
    assert reference["probe_sha256"] == hashlib.sha256(source).hexdigest()
    text = source.decode("utf-8")
    # Only the interface portion is approved here. Real PluginArray/MimeType
    # instances in the browser's planning capture belong to the later slice.
    interface_probe = text[text.index("  const tag ="):text.index("  const plugins = navigator.plugins;")]
    expression = "(() => {" + interface_probe + """
        return {
            interface: Object.assign({globalDescriptor:
                descriptorShape(Object.getOwnPropertyDescriptor(globalThis, 'Plugin'))},
                interfaceShape(Plugin)),
            invalid_receivers: invalidReceivers,
            constructor_arguments: constructorArguments,
            invalid_receiver_side_effects: sideEffects,
            iterator: iteratorBehavior
        };
    })()"""
    return expression, {key: reference["result"][key] for key in PROJECTION}


@pytest.mark.parametrize("mode", ["prod", "debug"])
@pytest.mark.parametrize("loads", [0, 1, 2], ids=["before-load", "loaded", "reloaded"])
def test_plugin_interface_shape_receivers_and_iteration_match_browser(
        browser_reference, capsys, mode, loads):
    expression, expected = browser_reference
    with liv8.Page(mode=mode) as page:
        for unused_generation in range(loads):
            page.load("<html></html>", BASE)
        capsys.readouterr()
        actual = json.loads(page.eval("JSON.stringify(" + expression + ")",
                                      name="plugin-interface-probe.js"))
        assert actual == expected
        output = capsys.readouterr().out
        if mode == "prod":
            assert output == ""
        else:
            assert "CALL window.Plugin(" in output
            assert "GET Plugin.prototype.item -> <Function>" in output
        assert not hasattr(liv8, "Plugin")


@pytest.mark.parametrize("mode", ["prod", "debug"])
def test_plugin_logs_constructor_member_reads_and_original_brand_errors(capsys, mode):
    with liv8.Page(mode=mode) as page:
        page.eval("""globalThis.pluginConstructor=Plugin;
            globalThis.pluginPrototype=Plugin.prototype;
            globalThis.pluginItem=Plugin.prototype.item;
            globalThis.pluginName=Object.getOwnPropertyDescriptor(Plugin.prototype,'name').get;
            globalThis.pluginEffects=0;
            globalThis.pluginPoison=new Proxy({}, {
                get(){pluginEffects++;throw Error('unexpected argument inspection');},
                getPrototypeOf(){pluginEffects++;throw Error('unexpected prototype inspection');}
            });""")
        capsys.readouterr()
        expressions = [
            ("pluginConstructor(pluginPoison)", "Illegal constructor"),
            ("new pluginConstructor(pluginPoison)", "Failed to construct 'Plugin': Illegal constructor"),
            ("pluginItem.call({},pluginPoison)", "Illegal invocation"),
            ("pluginName.call({})", "Illegal invocation"),
        ]
        for source, message in expressions:
            with pytest.raises(liv8.JSError) as caught:
                page.eval(source, name="plugin-errors.js")
            assert caught.value.name == "TypeError"
            assert caught.value.message == message
        assert isinstance(page.eval("pluginPrototype.item"), liv8.JSValue)
        assert page.eval("pluginEffects") == 0
        output = capsys.readouterr().out
        if mode == "prod":
            assert output == ""
        else:
            assert output.count("CALL window.Plugin(<Object>) !! TypeError:") == 2
            assert "CALL Plugin.prototype.item(<Object>) !! TypeError: Illegal invocation" in output
            assert "GET Plugin.prototype.name !! TypeError: Illegal invocation" in output
            assert "GET Plugin.prototype.item -> <Function>" in output


@pytest.mark.parametrize("pdf_enabled", [False, True])
def test_plugin_interface_and_native_collections_follow_pdf_configuration(pdf_enabled):
    with liv8.Page(environment={"pdfViewerEnabled": pdf_enabled}) as page:
        result = page.eval("""({
            interfaceType: typeof Plugin,
            collectionType: typeof PluginArray,
            pluginsArray: Array.isArray(navigator.plugins),
            pluginsFrozen: Object.isFrozen(navigator.plugins),
            pluginsLength: navigator.plugins.length,
            pluginsStable: navigator.plugins === navigator.plugins,
            itemType: typeof navigator.plugins.item,
            mimeTypesArray: Array.isArray(navigator.mimeTypes),
            mimeTypesFrozen: Object.isFrozen(navigator.mimeTypes),
            mimeTypesLength: navigator.mimeTypes.length,
            pdfViewerEnabled: navigator.pdfViewerEnabled
        })""", to_py=True)
        assert result == {
            "interfaceType": "function", "collectionType": "function",
            "pluginsArray": False, "pluginsFrozen": False, "pluginsLength": 5 if pdf_enabled else 0,
            "pluginsStable": True, "itemType": "function",
            "mimeTypesArray": False, "mimeTypesFrozen": False, "mimeTypesLength": 2 if pdf_enabled else 0,
            "pdfViewerEnabled": pdf_enabled,
        }


def test_plugin_constructor_and_prototype_are_page_owned_and_reset_on_reload():
    with liv8.Page() as first, liv8.Page() as second:
        old_constructor = first.eval("Plugin")
        first.eval("Plugin.prototype.item=function replacement(){return 'custom';};"
                   "globalThis.Plugin=function CustomPlugin(){};")
        assert first.eval("Plugin.name") == "CustomPlugin"
        assert second.eval("Plugin.name") == "Plugin"
        assert second.eval("Plugin.prototype.item.toString()") == "function item() { [native code] }"
        first.load("<html></html>", BASE)
        assert not old_constructor.context_alive
        assert first.eval("Plugin.name") == "Plugin"
        assert first.eval("Plugin.prototype.item.toString()") == "function item() { [native code] }"
