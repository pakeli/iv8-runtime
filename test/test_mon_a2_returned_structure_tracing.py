"""MON-A2: secondary field and index read tracing on host-returned arrays and dictionaries."""

import json

import pytest

from debug_log_capture import begin_debug_capture, operation_lines, read_debug_capture
import liv8


pytestmark = pytest.mark.skipif(
    not getattr(liv8, "_v8_linked", False), reason="requires a V8-linked build"
)

BASE = "https://mon-a2.test/"
HTML = (
    '<html><body>'
    '<form id="f"><input id="email" type="email" required value="bad"></form>'
    '<div id="d1">one</div><div id="d2">two</div>'
    '</body></html>'
)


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


def test_navigator_languages_uadata_and_capabilities_returned_structures(capsys):
    env = {
        "languages": ["zh-CN", "zh"],
        "userAgentData": {
            "brands": [{"brand": "Chromium", "version": "158"}],
            "mobile": False,
            "platform": "macOS",
            "architecture": "arm",
            "bitness": "64",
            "model": "",
            "platformVersion": "15.0.0",
            "uaFullVersion": "158.0.8127.88",
            "fullVersionList": [{"brand": "Chromium", "version": "158.0.8127.88"}],
            "wow64": False,
        },
    }
    with liv8.Page(env, mode="debug") as page:
        page.load(HTML, BASE)
        capsys.readouterr()
        page.eval(
            """
            globalThis.monA2Out = null;
            (async () => {
              const langs = navigator.languages;
              const l0 = langs[0];
              const lMissing = langs[9];
              const lLen = langs.length;

              const brands = navigator.userAgentData.brands;
              const b0 = brands[0];
              const bName = b0.brand;
              const bMissing = b0.nonExistentBrandField;

              const uaJson = navigator.userAgentData.toJSON();
              const uaPlat = uaJson.platform;

              const he = await navigator.userAgentData.getHighEntropyValues([
                'bitness', 'fullVersionList'
              ]);
              const bitness = he.bitness;
              const unrequestedArch = he.architecture;
              const fv0 = he.fullVersionList[0].version;

              const pads = navigator.getGamepads();
              const p0 = pads[0];
              const apps = await navigator.getInstalledRelatedApps();
              const appLen = apps.length;

              const langsDesc = Object.getOwnPropertyDescriptor(langs, '0');
              monA2Out = {
                l0, lMissingPresent: lMissing !== undefined, lLen,
                isArr: Array.isArray(langs) && Array.isArray(brands),
                protoOk: Object.getPrototypeOf(langs) === Array.prototype &&
                         Object.getPrototypeOf(uaJson) === Object.prototype,
                brandsFrozen: Object.isFrozen(brands),
                brandItemFrozen: Object.isFrozen(b0),
                sameBrandElem: brands[0] === b0,
                dataDesc: 'value' in langsDesc && !('get' in langsDesc),
                bName, bMissingPresent: bMissing !== undefined,
                uaPlat, bitness, archPresent: unrequestedArch !== undefined,
                fv0, p0, appLen,
              };
            })();
            """
        )
        page.run_until_idle(max_steps=10)
        out = operation_lines(capsys.readouterr().out)
        actual = page.eval("monA2Out", to_py=True)
        assert actual == {
            "l0": "zh-CN",
            "lMissingPresent": False,
            "lLen": 2,
            "isArr": True,
            "protoOk": True,
            "brandsFrozen": True,
            "brandItemFrozen": False,
            "sameBrandElem": True,
            "dataDesc": True,
            "bName": "Chromium",
            "bMissingPresent": False,
            "uaPlat": "macOS",
            "bitness": "64",
            "archPresent": False,
            "fv0": "158.0.8127.88",
            "p0": None,
            "appLen": 0,
        }
        for expected in (
            "GET navigator.languages -> <Array>",
            'GET navigator.languages["0"] -> "zh-CN"',
            'GET navigator.languages["9"] -> undefined',
            "GET navigator.languages.length -> 2",
            "GET navigator.userAgentData.brands -> <Array>",
            'GET NavigatorUAData.brands["0"] -> <Object>',
            'GET NavigatorUADataBrand.brand -> "Chromium"',
            "GET NavigatorUADataBrand.nonExistentBrandField -> undefined",
            "CALL navigator.userAgentData.toJSON() -> <Object>",
            'GET NavigatorUADataJSON.platform -> "macOS"',
            'GET UADataValues.bitness -> "64"',
            "GET UADataValues.architecture -> undefined",
            'GET NavigatorUAData.fullVersionList["0"] -> <Object>',
            'GET NavigatorUADataBrand.version -> "158.0.8127.88"',
            "CALL navigator.getGamepads() -> <Array>",
            'GET navigator.gamepads["0"] -> null',
            "GET navigator.relatedApps.length -> 0",
        ):
            assert expected in out, (expected, out)


def test_storage_performance_observer_dom_and_structural_queries_on_returned_values(capsys):
    with liv8.Page(mode="debug") as page:
        page.load(HTML, BASE)
        capsys.readouterr()
        page.eval(
            """
            globalThis.obsSummary = null;
            (async () => {
              const est = await navigator.storage.estimate();
              const q = est.quota;
              const missingDetails = est.usageDetails;
              const hasUsage = 'usage' in est;
              const hasDetails = Reflect.has(est, 'usageDetails');
              const ownDetails = Object.hasOwn(est, 'usageDetails');
              const estKeys = Object.keys(est);

              const bucket = await navigator.storageBuckets.open('b1');
              const bEst = await bucket.estimate();
              const bSubMissing = bEst.usageDetails.indexedDB;

              const pJson = performance.toJSON();
              const navStart = pJson.timing.navigationStart;
              const navType = pJson.navigation.type;

              performance.mark('m1');
              const entries = performance.getEntries();
              const e0 = entries[0];
              const eJson = e0.toJSON();
              const eName = eJson.name;
              const eMissing = eJson.missingPerfField;

              const sup1 = PerformanceObserver.supportedEntryTypes;
              const sup2 = PerformanceObserver.supportedEntryTypes;
              const s0 = sup1[0];
              const sMissing = sup1[5];

              let cbDropped = -1, cbEntryName = '', cbOptMissing = 'init';
              const po = new PerformanceObserver((list, obs, options) => {
                cbDropped = options.droppedEntriesCount;
                cbOptMissing = options.missingOption;
                cbEntryName = list.getEntries()[0].name;
              });
              po.observe({type: 'mark', buffered: true});

              const nodes = document.querySelectorAll('div');
              const n0Id = nodes[0].id;
              const nMissing = nodes[5];

              const validity = document.getElementById('email').validity;
              const isValid = validity.valid;
              const typeMis = validity.typeMismatch;
              const valMissing = validity.unknownValidityFlag;

              const constraints = navigator.mediaDevices.getSupportedConstraints();
              const hasWidth = constraints.width;
              const rectJson = new DOMRect(1, 2, 3, 4).toJSON();
              const rw = rectJson.width;

              obsSummary = {
                q, missingDetailsPresent: missingDetails !== undefined,
                hasUsage, hasDetails, ownDetails, estKeys,
                bSubMissingPresent: bSubMissing !== undefined,
                navStart, navType, eName, eMissingPresent: eMissing !== undefined,
                supSame: sup1 === sup2, supFrozen: Object.isFrozen(sup1),
                s0, sMissingPresent: sMissing !== undefined,
                n0Id, nMissingPresent: nMissing !== undefined,
                isValid, typeMis, valMissingPresent: valMissing !== undefined,
                hasWidth, rw,
                get cbDropped() { return cbDropped; },
                get cbEntryName() { return cbEntryName; },
                get cbOptMissingPresent() { return cbOptMissing !== undefined; },
              };
            })();
            """
        )
        page.run_until_idle(max_steps=10)
        out = operation_lines(capsys.readouterr().out)
        check = json.loads(page.eval("JSON.stringify(obsSummary)"))
        assert check["q"] == 10737418240
        assert check["missingDetailsPresent"] is False
        assert check["hasUsage"] is True
        assert check["hasDetails"] is False
        assert check["ownDetails"] is False
        assert sorted(check["estKeys"]) == ["quota", "usage"]
        assert check["bSubMissingPresent"] is False
        assert check["eName"] == "m1"
        assert check["eMissingPresent"] is False
        assert check["supSame"] is True
        assert check["supFrozen"] is True
        assert check["s0"] == "mark"
        assert check["sMissingPresent"] is False
        assert check["n0Id"] == "d1"
        assert check["nMissingPresent"] is False
        assert check["isValid"] is False
        assert check["typeMis"] is True
        assert check["valMissingPresent"] is False
        assert check["hasWidth"] is True
        assert check["rw"] == 3
        assert check["cbDropped"] == 0
        assert check["cbEntryName"] == "m1"
        assert check["cbOptMissingPresent"] is False

        for expected in (
            "GET StorageEstimate.quota -> 10737418240",
            "GET StorageEstimate.usageDetails -> undefined",
            "HAS StorageEstimate.usage -> true",
            "HAS StorageEstimate.usageDetails -> false",
            "KEYS StorageEstimate -> <Array>",
            "GET StorageUsageDetails.indexedDB -> undefined",
            "GET PerformanceJSON.timing -> <Object>",
            "GET PerformanceNavigationJSON.type -> 0",
            'GET PerformanceEntryList["0"] -> <PerformanceMark>',
            'GET PerformanceEntryJSON.name -> "m1"',
            "GET PerformanceEntryJSON.missingPerfField -> undefined",
            'GET PerformanceObserver.supportedEntryTypes["0"] -> "mark"',
            'GET PerformanceObserver.supportedEntryTypes["5"] -> undefined',
            "GET PerformanceObserverCallbackOptions.droppedEntriesCount -> 0",
            "GET PerformanceObserverCallbackOptions.missingOption -> undefined",
            'GET PerformanceObserverEntryList.entries["0"] -> <PerformanceMark>',
            'GET NodeList["0"] -> <HTMLDivElement>',
            'GET NodeList["5"] -> undefined',
            "GET ValidityState.valid -> false",
            "GET ValidityState.typeMismatch -> true",
            "GET ValidityState.unknownValidityFlag -> undefined",
            "GET MediaTrackSupportedConstraints.width -> true",
            "GET DOMRectJSON.width -> 3",
        ):
            assert expected in out, (expected, out)

        # Structural queries on returned structures must not double-emit.
        assert out.count("KEYS StorageEstimate -> <Array>") == 1


def test_prod_keeps_raw_unproxied_objects_and_debug_preserves_cloning_to_py_and_pollution_immunity(
    capsys,
):
    inspector_expr = (
        "[navigator.languages, navigator.userAgentData.brands, "
        "navigator.userAgentData.toJSON(), performance.toJSON(), "
        "PerformanceObserver.supportedEntryTypes, document.querySelectorAll('div')]"
    )
    with liv8.Page() as prod_page:
        prod_page.load(HTML, BASE)
        assert prod_page._native.devtools_enable()
        _protocol(prod_page, 1, "Runtime.disable")
        _, frames = _protocol(prod_page, 2, "Runtime.enable")
        (ctx_id,) = [
            f["params"]["context"]["id"]
            for f in frames
            if f.get("method") == "Runtime.executionContextCreated"
        ]
        evaluated, _ = _protocol(
            prod_page,
            3,
            "Runtime.evaluate",
            expression=inspector_expr,
            contextId=ctx_id,
        )
        arr_props, _ = _protocol(
            prod_page,
            4,
            "Runtime.getProperties",
            objectId=evaluated["result"]["objectId"],
            ownProperties=True,
        )
        req_id = 10
        for item in arr_props["result"]:
            if not item["name"].isdigit():
                continue
            obj_id = item["value"]["objectId"]
            props, _ = _protocol(
                prod_page, req_id, "Runtime.getProperties", objectId=obj_id
            )
            req_id += 1
            internal_names = {entry["name"] for entry in props.get("internalProperties", [])}
            assert "[[Handler]]" not in internal_names, (item["name"], internal_names)
            assert "[[Target]]" not in internal_names, (item["name"], internal_names)

    # Debug mode: to_py=True, structuredClone, postMessage, history.pushState, Blob,
    # MutationObserver attributeFilter, Object.prototype.toString, and Object/Reflect
    # monkey-patching immunity.
    with liv8.Page({"languages": ["en-US", "en"]}, mode="debug") as dbg_page:
        dbg_page.load(HTML, BASE)
        capsys.readouterr()

        # to_py=True unwraps internal structure proxies without emitting fake element reads.
        langs_py = dbg_page.eval("navigator.languages", to_py=True)
        assert langs_py == ["en-US", "en"]
        to_py_lines = capsys.readouterr().out.splitlines()
        assert to_py_lines == [
            "[<eval>:1:1] GET window.navigator -> <Navigator>",
            "[<eval>:1:11] GET navigator.languages -> <Array>",
        ]
        assert isinstance(
            dbg_page.eval("navigator.userAgentData.toJSON()", to_py=True), dict
        )
        assert isinstance(dbg_page.eval("performance.toJSON()", to_py=True), dict)
        capsys.readouterr()

        # User Proxies are never unwrapped by to_py=True or structuredClone.
        with pytest.raises(liv8.JSConversionError):
            dbg_page.eval("new Proxy({}, {})", to_py=True)
        capsys.readouterr()

        interop = dbg_page.eval(
            """
            (() => {
              const langs = navigator.languages;
              const ua = navigator.userAgentData.toJSON();
              const clonedLangs = structuredClone(langs);
              const clonedUa = structuredClone(ua);
              history.pushState({ langs, ua }, '', '/pushed');
              const pushedState = history.state;
              window.postMessage({ langs, ua }, '*');
              const blob = new Blob(langs);
              const mo = new MutationObserver(() => {});
              mo.observe(document.getElementById('d1'), {
                attributes: true,
                attributeFilter: langs,
              });
              mo.disconnect();

              let userProxyCloneThrew = false;
              try {
                structuredClone(new Proxy({}, {}));
              } catch (e) {
                userProxyCloneThrew = true;
              }
              let userProxyHistoryThrew = false;
              try {
                history.pushState(new Proxy({}, {}), '');
              } catch (e) {
                userProxyHistoryThrew = e.name === 'DataCloneError';
              }

              // Pollute Object.prototype and overwrite Reflect to ensure C++ traps stay immune.
              Object.prototype.getPrototypeOf = () => { throw new Error('hijacked proto'); };
              const savedReflectGet = Reflect.get;
              Reflect.get = () => 'hijacked-reflect';
              let immuneVal = '';
              let immuneProto = false;
              try {
                immuneVal = langs[0];
                immuneProto = Object.getPrototypeOf(langs) === Array.prototype;
              } finally {
                delete Object.prototype.getPrototypeOf;
                Reflect.get = savedReflectGet;
              }

              return {
                clonedLangs,
                clonedUaPlatform: clonedUa.platform,
                pushedLang0: pushedState.langs[0],
                blobSize: blob.size,
                userProxyCloneThrew,
                userProxyHistoryThrew,
                immuneVal,
                immuneProto,
              };
            })()
            """,
            to_py=True,
        )
        assert interop == {
            "clonedLangs": ["en-US", "en"],
            "clonedUaPlatform": dbg_page.eval("navigator.userAgentData.platform"),
            "pushedLang0": "en-US",
            "blobSize": 7,
            "userProxyCloneThrew": True,
            "userProxyHistoryThrew": True,
            "immuneVal": "en-US",
            "immuneProto": True,
        }

        # Object.prototype.toString.call(navigator.languages) emits no spurious Symbol.toStringTag read.
        dbg_page.eval("globalThis.cachedLangs = navigator.languages;")
        capsys.readouterr()
        assert (
            dbg_page.eval("Object.prototype.toString.call(cachedLangs)")
            == "[object Array]"
        )
        assert capsys.readouterr().out.splitlines() == [
            '[<eval>:1:27] CALL Object.prototype.toString.call(<Array>) -> "[object Array]"',
        ]
