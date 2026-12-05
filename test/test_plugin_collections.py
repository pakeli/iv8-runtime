"""Browser-derived native plugin/MIME collections and their Page lifecycle."""

import hashlib
import json
from pathlib import Path

import pytest

import liv8


pytestmark = pytest.mark.skipif(not getattr(liv8, "_v8_linked", False), reason="requires V8")
FIXTURES = Path(__file__).resolve().parent / "fixtures" / "plugin_collections"
BASE = "https://plugin-collections.test/"
HTML = "<html><body></body></html>"


@pytest.fixture(scope="module")
def browser_references():
    source = (FIXTURES / "probe.js").read_bytes()
    references = {}
    for enabled, filename in [(True, "chrome_enabled.json"), (False, "chrome_disabled.json")]:
        reference = json.loads((FIXTURES / filename).read_text(encoding="utf-8"))
        assert reference["probe_sha256"] == hashlib.sha256(source).hexdigest()
        references[enabled] = reference["result"]
    return source.decode("utf-8"), references


@pytest.mark.parametrize("pdf_enabled", [False, True], ids=["pdf-disabled", "pdf-enabled"])
@pytest.mark.parametrize("mode", ["prod", "debug"])
@pytest.mark.parametrize("loads", [0, 1, 2], ids=["before-load", "loaded", "reloaded"])
def test_plugin_collections_match_browser_profile(browser_references, capsys, pdf_enabled, mode, loads):
    source, references = browser_references
    with liv8.Page(environment={"pdfViewerEnabled": pdf_enabled}, mode=mode) as page:
        for unused_generation in range(loads):
            page.load(HTML, BASE)
        capsys.readouterr()
        actual = json.loads(page.eval("JSON.stringify((" + source + ")())",
                                      name="plugin-collections-reference.js"))
        assert actual == references[pdf_enabled]
        output = capsys.readouterr().out
        if mode == "prod":
            assert output == ""
        else:
            assert "GET navigator.plugins -> <PluginArray>" in output
            assert "GET navigator.mimeTypes -> <MimeTypeArray>" in output


@pytest.mark.parametrize("mode", ["prod", "debug"])
def test_plugin_values_methods_and_individual_mime_ownership_are_logged(capsys, mode):
    with liv8.Page(environment={"pdfViewerEnabled": True}, mode=mode) as page:
        page.load("<script>navigator.plugins.item(0).name;</script>", BASE)
        initial_output = capsys.readouterr().out
        if mode == "debug":
            assert "CALL PluginArray.item(0) -> <Plugin>" in initial_output
            assert 'GET Plugin.name -> "PDF Viewer"' in initial_output
        else:
            assert initial_output == ""
        result = page.eval("""(() => {
            const collection = navigator.plugins;
            const plugin = collection.namedItem('PDF Viewer');
            const mime = plugin.item(0);
            const globalMime = navigator.mimeTypes.namedItem('application/pdf');
            return {
                collectionTag: Object.prototype.toString.call(collection),
                pluginTag: Object.prototype.toString.call(plugin),
                mimeTag: Object.prototype.toString.call(mime),
                pluginName: plugin.name, filename: plugin.filename,
                description: plugin.description, mimeType: mime.type,
                suffixes: mime.suffixes, mimeDescription: mime.description,
                ownPlugin: mime.enabledPlugin === plugin,
                globalPlugin: globalMime.enabledPlugin === collection[0],
                missingPlugin: collection.item(999),
                missingNamedPlugin: collection.namedItem('not-present'),
                missingMime: plugin.item(999),
                missingNamedMime: plugin.namedItem('not-present'),
                missingProperty: collection.notPresent === undefined,
                missingIndex: collection[999] === undefined,
                refreshIsUndefined: collection.refresh() === undefined
            };
        })()""", to_py=True, name="plugin-values.js")
        assert result == {
            "collectionTag": "[object PluginArray]", "pluginTag": "[object Plugin]",
            "mimeTag": "[object MimeType]", "pluginName": "PDF Viewer",
            "filename": "internal-pdf-viewer", "description": "Portable Document Format",
            "mimeType": "application/pdf", "suffixes": "pdf",
            "mimeDescription": "Portable Document Format", "ownPlugin": True,
            "globalPlugin": True, "missingPlugin": None, "missingNamedPlugin": None,
            "missingMime": None, "missingNamedMime": None,
            "missingProperty": True, "missingIndex": True, "refreshIsUndefined": True,
        }
        output = capsys.readouterr().out
        if mode == "prod":
            assert output == ""
        else:
            assert 'CALL PluginArray.namedItem("PDF Viewer") -> <Plugin>' in output
            assert "CALL Plugin.item(0) -> <MimeType>" in output
            assert 'GET MimeType.type -> "application/pdf"' in output
            assert "CALL PluginArray.item(999) -> null" in output
            assert "CALL PluginArray.refresh() -> undefined" in output
            assert "GET MimeType.enabledPlugin -> <Plugin>" in output


@pytest.mark.parametrize("mode", ["prod", "debug"])
def test_cached_native_methods_reject_wrong_receivers_before_argument_inspection(capsys, mode):
    with liv8.Page(environment={"pdfViewerEnabled": True}, mode=mode) as page:
        page.load(HTML, BASE)
        capsys.readouterr()
        result = page.eval("""(() => {
            let effects = 0;
            const poison = new Proxy({}, {get(){effects++;throw Error('argument inspected');},
                getPrototypeOf(){effects++;throw Error('prototype inspected');}});
            const targets = [
                [PluginArray, navigator.plugins, ['item', 'namedItem', 'refresh'], ['length']],
                [MimeTypeArray, navigator.mimeTypes, ['item', 'namedItem'], ['length']],
                [Plugin, navigator.plugins[0], ['item', 'namedItem'], ['name', 'filename', 'description', 'length']],
                [MimeType, navigator.mimeTypes[0], [], ['type', 'suffixes', 'description', 'enabledPlugin']]
            ];
            let rejected = 0, attempted = 0;
            for (const [constructor, valid, methods, properties] of targets) {
                for (const receiver of [{}, constructor.prototype, Object.create(constructor.prototype),
                        null, undefined, new Proxy(valid,{get(){effects++;throw Error('receiver inspected');}})]) {
                    for (const name of methods) {
                        attempted++;
                        try { constructor.prototype[name].call(receiver, poison); }
                        catch (error) { if(error instanceof TypeError && error.message==='Illegal invocation') rejected++; }
                    }
                    for (const name of properties) {
                        attempted++;
                        try { Object.getOwnPropertyDescriptor(constructor.prototype,name).get.call(receiver); }
                        catch (error) { if(error instanceof TypeError && error.message==='Illegal invocation') rejected++; }
                    }
                }
            }
            return {allRejected:attempted>0 && attempted===rejected,effects};
        })()""", to_py=True, name="plugin-receiver-errors.js")
        assert result == {"allRejected": True, "effects": 0}
        output = capsys.readouterr().out
        if mode == "prod":
            assert output == ""
        else:
            assert "CALL PluginArray.prototype.item(<Object>) !! TypeError: Illegal invocation" in output
            assert "GET MimeType.prototype.enabledPlugin !! TypeError: Illegal invocation" in output


def test_plugin_collection_reload_and_page_isolation_invalidate_old_values():
    with liv8.Page(environment={"pdfViewerEnabled": True}) as enabled, liv8.Page() as disabled:
        enabled.load(HTML, BASE)
        disabled.load(HTML, BASE)
        wrappers = [enabled.eval(expression) for expression in [
            "navigator.plugins", "navigator.plugins[0]", "navigator.plugins[0][0]", "navigator.mimeTypes"]]
        enabled.eval("navigator.plugins.extra='local';Plugin.prototype.extra='prototype';"
                     "globalThis.cachedPlugins=navigator.plugins;globalThis.cachedMime=navigator.mimeTypes;")
        assert enabled.eval("cachedPlugins===navigator.plugins && cachedMime===navigator.mimeTypes")
        assert disabled.eval("navigator.plugins.length") == 0
        assert disabled.eval("navigator.plugins.extra===undefined && Plugin.prototype.extra===undefined")
        enabled.load(HTML, BASE + "reload")
        assert all(not wrapper.context_alive for wrapper in wrappers)
        for wrapper in wrappers:
            with pytest.raises(liv8.JSContextDisposedError):
                wrapper.to_py()
        assert enabled.eval("navigator.plugins.length") == 5
        assert enabled.eval("navigator.plugins.extra===undefined && Plugin.prototype.extra===undefined")
        current = enabled.eval("navigator.plugins[0][0]")
        enabled.dispose()
        assert not current.context_alive
        assert disabled.eval("navigator.mimeTypes.length") == 0


@pytest.mark.parametrize("mode", ["prod", "debug"])
def test_ephemeral_plugin_mime_wrappers_are_collected_without_losing_stable_entries(capsys, mode):
    with liv8.Page(environment={"pdfViewerEnabled": True}, mode=mode) as page:
        page.load(HTML, BASE)
        page.eval("globalThis.savedPlugin=navigator.plugins[0];globalThis.savedGlobalMime=navigator.mimeTypes[0]")
        page._native.collect_garbage_for_testing()
        baseline = page._native.ephemeral_host_object_count()
        capsys.readouterr()
        page.eval("""(() => {
            for (let index=0;index<80;index++) {
                const mime=savedPlugin.item(index%2);
                if(mime.enabledPlugin!==savedPlugin)throw Error('lost owner');
            }
        })()""")
        page._native.collect_garbage_for_testing()
        assert page._native.ephemeral_host_object_count() == baseline
        assert page.eval("savedPlugin===navigator.plugins[0] && savedGlobalMime===navigator.mimeTypes[0]")
        if mode == "debug":
            output = capsys.readouterr().out
            assert output.count("CALL Plugin.item(") == 80
            assert output.count("GET MimeType.enabledPlugin -> <Plugin>") == 80
        else:
            assert capsys.readouterr().out == ""



def test_retained_plugin_mime_survives_gc_then_releases_when_unreachable():
    with liv8.Page(environment={"pdfViewerEnabled": True}) as page:
        page.load(HTML, BASE)
        page.eval("globalThis.savedPlugin=navigator.plugins[0];globalThis.savedMime=navigator.mimeTypes[0]")
        page._native.collect_garbage_for_testing()
        baseline = page._native.ephemeral_host_object_count()
        page.eval("globalThis.heldMime=savedPlugin.item(0)")
        page._native.collect_garbage_for_testing()
        assert page._native.ephemeral_host_object_count() == baseline + 1
        assert page.eval("heldMime.type==='application/pdf' && heldMime.enabledPlugin===savedPlugin && "
                         "savedMime===navigator.mimeTypes[0]")
        page.eval("heldMime=null")
        page._native.collect_garbage_for_testing()
        assert page._native.ephemeral_host_object_count() == baseline


@pytest.mark.parametrize("pdf_enabled", [False, True])
@pytest.mark.parametrize("mode", ["prod", "debug"])
def test_refresh_records_bounded_reload_intent_without_replacing_page_state(capsys, pdf_enabled, mode):
    with liv8.Page(environment={"pdfViewerEnabled": pdf_enabled}, mode=mode) as page:
        page.load(HTML, BASE)
        page.eval("""globalThis.refreshCollection=navigator.plugins;
            globalThis.refreshState={marker:23};
            history.pushState({kept:17},'', '/updated?query=1#part');""")
        capsys.readouterr()
        assert page.eval("""(() => {
            if(navigator.plugins.refresh()!==undefined)return false;
            for(const value of [false,undefined,null,0,NaN,''])
                if(navigator.plugins.refresh(value)!==undefined)return false;
            return true;
        })()""", name="plugin-refresh-falsy.js")
        assert page.read_navigation_requests()["requests"] == []
        assert page.eval("""(() => {
            let inspected=0;
            const poison=new Proxy({}, {
                get(){inspected++;throw Error('refresh argument inspected');},
                getPrototypeOf(){inspected++;throw Error('refresh prototype inspected');}
            });
            const direct=navigator.plugins.refresh(true)===undefined;
            const object=navigator.plugins.refresh(poison)===undefined;
            return direct && object && inspected===0;
        })()""", name="plugin-refresh-truthy.js")
        requests = page.read_navigation_requests()["requests"]
        assert [(request["operation"], request["url"], request["resource_name"])
                for request in requests] == [
            ("reload", "https://plugin-collections.test/updated?query=1#part", "plugin-refresh-truthy.js"),
            ("reload", "https://plugin-collections.test/updated?query=1#part", "plugin-refresh-truthy.js"),
        ]
        assert len({request["generation"] for request in requests}) == 1
        assert page.run_until_idle() is True
        assert page.eval("refreshCollection===navigator.plugins && refreshState.marker===23 && history.state.kept===17")
        assert page.eval("navigator.plugins.length") == (5 if pdf_enabled else 0)
        assert page.ready_state == "complete"
        output = capsys.readouterr().out
        if mode == "prod":
            assert output == ""
        else:
            assert "CALL PluginArray.refresh(true) -> undefined" in output
            assert "CALL PluginArray.refresh(<Object>) -> undefined" in output


@pytest.fixture(scope="module")
def browser_edge_references():
    source = (FIXTURES / "edge_probe.js").read_bytes()
    captured = json.loads((FIXTURES / "chrome_edges.json").read_text(encoding="utf-8"))
    references = {}
    for enabled, profile in [(False, "disabled"), (True, "enabled")]:
        reference = captured["profiles"][profile]
        assert reference["probe_sha256"] == hashlib.sha256(source).hexdigest()
        references[enabled] = reference["result"]
    return source.decode("utf-8"), references


@pytest.mark.parametrize("pdf_enabled", [False, True], ids=["pdf-disabled", "pdf-enabled"])
@pytest.mark.parametrize("mode", ["prod", "debug"])
def test_plugin_collection_proxy_prototypes_and_alternate_receivers_match_browser(
        browser_edge_references, capsys, pdf_enabled, mode):
    source, references = browser_edge_references
    with liv8.Page(environment={"pdfViewerEnabled": pdf_enabled}, mode=mode) as page:
        page.load(HTML, BASE)
        capsys.readouterr()
        actual = json.loads(page.eval("JSON.stringify((" + source + ")())",
                                      name="plugin-collection-edges.js"))
        assert actual == references[pdf_enabled]
        if mode == "prod":
            assert capsys.readouterr().out == ""
