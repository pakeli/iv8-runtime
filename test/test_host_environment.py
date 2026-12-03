"""M11-1/M11-24..M11-27/M11-35 acceptance tests: configurable host-environment.

`Page(environment=...)` configures the page's read-only environment surface and
`Page.get_default_environment()` returns the default template as a plain dict. The
original eleven keys map onto navigator.userAgent / platform / language / webdriver,
screen.width / height / availWidth / availHeight, and window.devicePixelRatio /
innerWidth / innerHeight. M11-24..M11-27 add navigator metadata/identity fields,
screen color/pixel depth, and outer window geometry. M11-35 adds navigator
touch/PDF/DNT/connection metadata and screen avail offsets. PRESENCE-01 adds
appVersion/deviceMemory/userAgentData (39 flat keys total).

Every value is a fixed constant (never OS/display/locale-derived), the whole surface
is read-only from JS, values stay identical across repeated `load()` generations, and
validation is strict and happens in the Python facade before any page exists — so a
bad environment never leaves a partially-installed page. M11-1 adds no network,
animation-frame or canvas/webgl surface. The UA-CH additions are configured
metadata; no device information is collected.
"""

from copy import deepcopy

import pytest

import liv8

v8_linked = getattr(liv8, "_v8_linked", False)
on_only = pytest.mark.skipif(not v8_linked, reason="requires a V8-linked build")

BASE = "https://environment.test/"

# The full key set Page(environment=...) accepts, with each key's required type.
EXPECTED_KEYS = {
    "userAgent": str,
    "appVersion": str,
    "deviceMemory": float,
    "userAgentData": dict,
    "platform": str,
    "language": str,
    "webdriver": bool,
    "languages": list,
    "onLine": bool,
    "cookieEnabled": bool,
    "hardwareConcurrency": int,
    "appName": str,
    "appCodeName": str,
    "product": str,
    "vendor": str,
    "vendorSub": str,
    "productSub": str,
    "maxTouchPoints": int,
    "pdfViewerEnabled": bool,
    "doNotTrack": str,
    "connectionEffectiveType": str,
    "connectionRtt": int,
    "connectionDownlink": float,
    "connectionSaveData": bool,
    "screenWidth": int,
    "screenHeight": int,
    "availWidth": int,
    "availHeight": int,
    "screenAvailLeft": int,
    "screenAvailTop": int,
    "screenColorDepth": int,
    "screenPixelDepth": int,
    "devicePixelRatio": float,
    "innerWidth": int,
    "innerHeight": int,
    "outerWidth": int,
    "outerHeight": int,
    "screenX": int,
    "screenY": int,
}

# The documented defaults. The four navigator values must match what M2-3 shipped,
# so an unconfigured page is behaviourally unchanged by M11-1.
EXPECTED_DEFAULTS = {
    "userAgent": "Mozilla/5.0 (compatible; iv8)",
    "appVersion": "5.0 (compatible; iv8)",
    "deviceMemory": 8.0,
    "userAgentData": {
        "brands": [], "mobile": False, "platform": "", "architecture": "",
        "bitness": "", "model": "", "platformVersion": "", "uaFullVersion": "",
        "fullVersionList": [], "wow64": False,
    },
    "platform": "iv8",
    "language": "en-US",
    "webdriver": False,
    "languages": ["en-US", "en"],
    "onLine": True,
    "cookieEnabled": True,
    "hardwareConcurrency": 8,
    "appName": "Netscape",
    "appCodeName": "Mozilla",
    "product": "Gecko",
    "vendor": "",
    "vendorSub": "",
    "productSub": "20100101",
    "maxTouchPoints": 0,
    "pdfViewerEnabled": False,
    "doNotTrack": "0",
    "connectionEffectiveType": "4g",
    "connectionRtt": 50,
    "connectionDownlink": 10.0,
    "connectionSaveData": False,
    "screenWidth": 1920,
    "screenHeight": 1080,
    "availWidth": 1920,
    "availHeight": 1040,
    "screenAvailLeft": 0,
    "screenAvailTop": 0,
    "screenColorDepth": 24,
    "screenPixelDepth": 24,
    "devicePixelRatio": 1.0,
    "innerWidth": 1280,
    "innerHeight": 720,
    "outerWidth": 1280,
    "outerHeight": 720,
    "screenX": 0,
    "screenY": 0,
}

# The JS expression that reads each environment key, for value round-tripping.
JS_READER = {
    "userAgent": "navigator.userAgent",
    "appVersion": "navigator.appVersion",
    "deviceMemory": "navigator.deviceMemory",
    "userAgentData": "navigator.userAgentData",
    "platform": "navigator.platform",
    "language": "navigator.language",
    "webdriver": "navigator.webdriver",
    "languages": "navigator.languages",
    "onLine": "navigator.onLine",
    "cookieEnabled": "navigator.cookieEnabled",
    "hardwareConcurrency": "navigator.hardwareConcurrency",
    "appName": "navigator.appName",
    "appCodeName": "navigator.appCodeName",
    "product": "navigator.product",
    "vendor": "navigator.vendor",
    "vendorSub": "navigator.vendorSub",
    "productSub": "navigator.productSub",
    "maxTouchPoints": "navigator.maxTouchPoints",
    "pdfViewerEnabled": "navigator.pdfViewerEnabled",
    "doNotTrack": "navigator.doNotTrack",
    "connectionEffectiveType": "navigator.connection.effectiveType",
    "connectionRtt": "navigator.connection.rtt",
    "connectionDownlink": "navigator.connection.downlink",
    "connectionSaveData": "navigator.connection.saveData",
    "screenWidth": "screen.width",
    "screenHeight": "screen.height",
    "availWidth": "screen.availWidth",
    "availHeight": "screen.availHeight",
    "screenAvailLeft": "screen.availLeft",
    "screenAvailTop": "screen.availTop",
    "screenColorDepth": "screen.colorDepth",
    "screenPixelDepth": "screen.pixelDepth",
    "devicePixelRatio": "devicePixelRatio",
    "innerWidth": "innerWidth",
    "innerHeight": "innerHeight",
    "outerWidth": "outerWidth",
    "outerHeight": "outerHeight",
    "screenX": "screenX",
    "screenY": "screenY",
}


def _read_env(page, key):
    if key == "userAgentData":
        page.eval("""globalThis.__iv8_environment_result = undefined;
            navigator.userAgentData.getHighEntropyValues([
                'architecture', 'bitness', 'model', 'platformVersion',
                'uaFullVersion', 'fullVersionList', 'wow64'
            ]).then(value => { globalThis.__iv8_environment_result = value; });""")
        page.run_jobs()
        return page.eval("__iv8_environment_result", to_py=True)
    # to_py=True is needed for the languages array; scalars are unchanged.
    return page.eval(JS_READER[key], to_py=True)

# A full override set, every value distinct from the default so a leaked default is
# always visible as a failure.
OVERRIDE = {
    "userAgent": "Mozilla/5.0 (X11; Linux x86_64) custom/1.0",
    "appVersion": "configured-app-version",
    "deviceMemory": 4.0,
    "userAgentData": {
        "brands": [{"brand": "ConfiguredBrowser", "version": "3"}],
        "mobile": True, "platform": "Linux", "architecture": "x86", "bitness": "64",
        "model": "configured-model", "platformVersion": "1.2.3", "uaFullVersion": "3.4.5.6",
        "fullVersionList": [{"brand": "ConfiguredBrowser", "version": "3.4.5.6"}],
        "wow64": True,
    },
    "platform": "Linux x86_64",
    "language": "zh-CN",
    "webdriver": True,
    "languages": ["fr-FR", "fr"],
    "onLine": False,
    "cookieEnabled": False,
    "hardwareConcurrency": 4,
    "appName": "CustomApp",
    "appCodeName": "CustomCode",
    "product": "CustomProduct",
    "vendor": "CustomVendor",
    "vendorSub": "CustomSub",
    "productSub": "CustomProductSub",
    "maxTouchPoints": 7,
    "pdfViewerEnabled": True,
    "doNotTrack": "1",
    "connectionEffectiveType": "2g",
    "connectionRtt": 250,
    "connectionDownlink": 0.5,
    "connectionSaveData": True,
    "screenWidth": 2560,
    "screenHeight": 1440,
    "availWidth": 2550,
    "availHeight": 1400,
    "screenAvailLeft": 5,
    "screenAvailTop": 7,
    "screenColorDepth": 30,
    "screenPixelDepth": 30,
    "devicePixelRatio": 2.5,
    "innerWidth": 1024,
    "innerHeight": 768,
    "outerWidth": 1111,
    "outerHeight": 777,
    "screenX": 12,
    "screenY": 34,
}


# --- API-shape guards (both build modes) -----------------------------------------

def test_surface_shape():
    assert callable(getattr(liv8.Page, "get_default_environment", None))
    # M11-1 adds exactly one new Page method; no setter / reconfigure surface.
    for forbidden in ("set_environment", "environment", "update_environment",
                      "configure", "set_user_agent"):
        assert not hasattr(liv8.Page, forbidden)


def test_no_new_module_level_surface():
    for forbidden in ("screen", "navigator", "devicePixelRatio", "Environment",
                      "HostEnvironment"):
        assert not hasattr(liv8, forbidden)


def test_non_goals_absent_from_page():
    # M11-1 must not drag in networking, animation frames, UA-CH, or canvas/webgl.
    for forbidden in ("fetch", "request_animation_frame", "user_agent_data",
                      "canvas", "webgl", "set_viewport"):
        assert not hasattr(liv8.Page, forbidden)


# --- get_default_environment(): shape, types, isolation --------------------------

def test_default_environment_shape_and_types():
    env = liv8.Page.get_default_environment()
    assert isinstance(env, dict)
    assert set(env) == set(EXPECTED_KEYS)
    for key, expected_type in EXPECTED_KEYS.items():
        assert type(env[key]) is expected_type, key


def test_default_environment_values():
    assert liv8.Page.get_default_environment() == EXPECTED_DEFAULTS


def test_default_environment_returns_a_fresh_copy():
    first = liv8.Page.get_default_environment()
    first["userAgent"] = "mutated"
    first["screenWidth"] = -1
    first["languages"].append("mutated")
    first["userAgentData"]["platform"] = "mutated"
    first["userAgentData"]["brands"].append({"brand": "mutated", "version": "0"})
    first["userAgentData"]["fullVersionList"].append({"brand": "mutated", "version": "0.0"})
    del first["language"]
    # A later call is unaffected by mutating an earlier result.
    assert liv8.Page.get_default_environment() == EXPECTED_DEFAULTS


def test_default_environment_callable_without_a_page():
    # Available on the class in BOTH build modes (it touches no native state), so a
    # skeleton build can still read the template.
    assert liv8.Page.get_default_environment()["platform"] == "iv8"


# --- default values are visible in JS --------------------------------------------

@on_only
def test_js_reports_defaults_when_unconfigured():
    with liv8.Page() as page:
        for key, expected in EXPECTED_DEFAULTS.items():
            assert _read_env(page, key) == expected, key


@on_only
def test_environment_none_matches_omitted():
    with liv8.Page(environment=None) as page:
        assert page.eval("navigator.userAgent") == EXPECTED_DEFAULTS["userAgent"]
        assert page.eval("screen.width") == EXPECTED_DEFAULTS["screenWidth"]


@on_only
def test_empty_mapping_yields_defaults():
    with liv8.Page(environment={}) as page:
        for key, expected in EXPECTED_DEFAULTS.items():
            assert _read_env(page, key) == expected, key


@on_only
def test_screen_and_window_objects_exist():
    with liv8.Page() as page:
        assert page.eval("typeof screen") == "object"
        assert page.eval("typeof devicePixelRatio") == "number"
        assert page.eval("typeof innerWidth") == "number"
        # window is the global, so window.innerWidth is the same property.
        assert page.eval("window.innerWidth === innerWidth") is True
        assert page.eval("window.screen === screen") is True


# --- override values --------------------------------------------------------------

@on_only
def test_full_override_visible_in_js():
    with liv8.Page(environment=OVERRIDE) as page:
        for key, expected in OVERRIDE.items():
            assert _read_env(page, key) == expected, key


@on_only
@pytest.mark.parametrize("key", sorted(EXPECTED_KEYS))
def test_single_key_override_leaves_the_rest_at_default(key):
    expected_environment = deepcopy(EXPECTED_DEFAULTS)
    expected_environment[key] = deepcopy(OVERRIDE[key])
    if key == "userAgent":
        expected_environment["appVersion"] = "5.0 (X11; Linux x86_64) custom/1.0"
        expected_environment["userAgentData"]["platform"] = "Linux"
    elif key == "platform":
        expected_environment["userAgentData"]["platform"] = "Linux"
    with liv8.Page(environment={key: OVERRIDE[key]}) as page:
        for other, expected in expected_environment.items():
            assert _read_env(page, other) == expected, other


@on_only
def test_int_accepted_for_device_pixel_ratio():
    # devicePixelRatio takes an int or a float and is stored as float Python-side.
    assert type(liv8.Page.get_default_environment()["devicePixelRatio"]) is float
    with liv8.Page(environment={"devicePixelRatio": 3}) as page:
        assert page.eval("devicePixelRatio") == 3
        # JS sees a Number; the M1 converter maps an integral Number back to a
        # Python int, so compare numerically rather than by Python type.
        assert page.eval("typeof devicePixelRatio") == "number"


@on_only
def test_fractional_device_pixel_ratio_round_trips():
    # A non-integral ratio must survive the double round-trip exactly.
    with liv8.Page(environment={"devicePixelRatio": 2.5}) as page:
        value = page.eval("devicePixelRatio")
        assert value == 2.5
        assert isinstance(value, float)
    with liv8.Page(environment={"devicePixelRatio": 1.25}) as page:
        assert page.eval("devicePixelRatio") == 1.25


@on_only
def test_avail_dimensions_are_independent_of_screen_dimensions():
    # avail* are configured values, never computed from width/height.
    env = {"screenWidth": 800, "screenHeight": 600,
           "availWidth": 1234, "availHeight": 567}
    with liv8.Page(environment=env) as page:
        assert page.eval("screen.width") == 800
        assert page.eval("screen.availWidth") == 1234
        assert page.eval("screen.availHeight") == 567


@on_only
def test_environment_mapping_is_copied_not_aliased():
    env = deepcopy(OVERRIDE)
    with liv8.Page(environment=env) as page:
        env["userAgent"] = "mutated-after-construction"
        env["screenWidth"] = -1
        env["userAgentData"]["brands"][0]["brand"] = "mutated-after-construction"
        env["userAgentData"]["fullVersionList"][0]["version"] = "mutated-after-construction"
        # The page keeps the values it was constructed with.
        assert page.eval("navigator.userAgent") == OVERRIDE["userAgent"]
        assert page.eval("screen.width") == OVERRIDE["screenWidth"]
        assert _read_env(page, "userAgentData") == OVERRIDE["userAgentData"]


@on_only
def test_pages_are_independent():
    with liv8.Page(environment={"userAgent": "page-a"}) as a, \
            liv8.Page(environment={"userAgent": "page-b"}) as b:
        assert a.eval("navigator.userAgent") == "page-a"
        assert b.eval("navigator.userAgent") == "page-b"
        # A default page alongside configured ones still reports the default.
        with liv8.Page() as c:
            assert c.eval("navigator.userAgent") == EXPECTED_DEFAULTS["userAgent"]


# --- read-only from JS ------------------------------------------------------------

@on_only
def test_environment_surface_is_read_only():
    with liv8.Page(environment=OVERRIDE) as page:
        # Sloppy-mode writes to read-only properties are silent no-ops.
        assert page.eval("navigator.userAgent = 'x'; navigator.userAgent") \
            == OVERRIDE["userAgent"]
        assert page.eval("navigator.webdriver = false; navigator.webdriver") is True
        assert page.eval("navigator.appVersion = 'x'; navigator.appVersion") == OVERRIDE["appVersion"]
        assert page.eval("navigator.deviceMemory = 1; navigator.deviceMemory") == OVERRIDE["deviceMemory"]
        page.eval("navigator.userAgentData = {}; navigator.userAgentData.brands = [];")
        assert _read_env(page, "userAgentData") == OVERRIDE["userAgentData"]
        assert page.eval("screen.width = 1; screen.width") \
            == OVERRIDE["screenWidth"]
        assert page.eval("screen.availHeight = 1; screen.availHeight") \
            == OVERRIDE["availHeight"]
        assert page.eval("devicePixelRatio = 9; devicePixelRatio") \
            == OVERRIDE["devicePixelRatio"]
        assert page.eval("innerWidth = 9; innerWidth") == OVERRIDE["innerWidth"]
        assert page.eval("innerHeight = 9; innerHeight") == OVERRIDE["innerHeight"]
        assert page.eval("navigator.onLine = true; navigator.onLine") is False
        assert page.eval("navigator.languages = []; navigator.languages.join(',')") \
            == "fr-FR,fr"
        assert page.eval("screen.colorDepth = 1; screen.colorDepth") \
            == OVERRIDE["screenColorDepth"]
        assert page.eval("outerWidth = 9; outerWidth") == OVERRIDE["outerWidth"]
        assert page.eval("screenX = 9; screenX") == OVERRIDE["screenX"]


@on_only
def test_strict_mode_write_raises_type_error():
    with liv8.Page() as page:
        with pytest.raises(liv8.JSError) as info:
            page.eval("'use strict'; innerWidth = 5")
        assert info.value.name == "TypeError"
        with pytest.raises(liv8.JSError):
            page.eval("'use strict'; screen.width = 5")


# --- values persist across repeated load() ----------------------------------------

@on_only
def test_values_survive_repeated_load():
    with liv8.Page(environment=OVERRIDE) as page:
        for generation in range(3):
            page.load("<html><body></body></html>", f"{BASE}{generation}")
            for key, expected in OVERRIDE.items():
                assert _read_env(page, key) == expected, (generation, key)


@on_only
def test_defaults_survive_repeated_load():
    with liv8.Page() as page:
        page.load("<html><body></body></html>", BASE)
        for key, expected in EXPECTED_DEFAULTS.items():
            assert _read_env(page, key) == expected, key


@on_only
def test_html_scripts_observe_the_configured_environment():
    # A script running during load() sees the configured values, not the defaults.
    html = """
    <html><body><script>
      globalThis.seenAgent = navigator.userAgent;
      globalThis.seenWidth = screen.width;
      globalThis.seenRatio = devicePixelRatio;
    </script></body></html>
    """
    with liv8.Page(environment=OVERRIDE) as page:
        page.load(html, BASE)
        assert page.eval("seenAgent") == OVERRIDE["userAgent"]
        assert page.eval("seenWidth") == OVERRIDE["screenWidth"]
        assert page.eval("seenRatio") == OVERRIDE["devicePixelRatio"]


@on_only
def test_failed_load_does_not_change_the_environment():
    with liv8.Page(environment=OVERRIDE) as page:
        with pytest.raises(liv8.JSError):
            page.load("<html><body><script>throw new Error('x')</script></body></html>",
                      BASE)
        # The generation installed before the failing script still reports the
        # configured values (no rollback, no environment loss).
        assert page.eval("navigator.userAgent") == OVERRIDE["userAgent"]
        assert page.eval("screen.width") == OVERRIDE["screenWidth"]
        assert page.eval("innerHeight") == OVERRIDE["innerHeight"]


# --- strict validation: type errors ----------------------------------------------

def test_non_mapping_environment_raises_type_error():
    for bad in ("string", 42, 1.5, True, [("userAgent", "x")], object(),
                ("userAgent", "x")):
        with pytest.raises(TypeError, match="environment must be a mapping"):
            liv8.Page(environment=bad)


def test_unknown_key_raises_type_error():
    for bad_key in ("userAgentDataExtra", "colorDepth", "pixelDepth", "", "useragent",
                    "UserAgent"):
        with pytest.raises(TypeError, match="unknown environment key"):
            liv8.Page(environment={bad_key: 1})


def test_unknown_key_rejected_even_beside_valid_keys():
    with pytest.raises(TypeError, match="unknown environment key"):
        liv8.Page(environment={"userAgent": "ok", "colorDepth": 24})


@pytest.mark.parametrize("key", ["userAgent", "appVersion", "platform", "language",
                                 "appName", "appCodeName", "product", "vendor",
                                 "vendorSub", "productSub", "doNotTrack",
                                 "connectionEffectiveType"])
def test_string_keys_reject_non_strings(key):
    for bad in (1, 1.0, True, None, [], {}, b"bytes"):
        with pytest.raises(TypeError, match="must be a str"):
            liv8.Page(environment={key: bad})


@pytest.mark.parametrize("key", ["webdriver", "onLine", "cookieEnabled",
                                 "pdfViewerEnabled", "connectionSaveData"])
def test_bool_keys_reject_non_bools(key):
    for bad in (1, 0, "true", None, [], 1.0):
        with pytest.raises(TypeError, match="must be a bool"):
            liv8.Page(environment={key: bad})


@pytest.mark.parametrize("key", ["hardwareConcurrency", "maxTouchPoints",
                                 "connectionRtt", "screenWidth",
                                 "screenHeight", "availWidth", "availHeight",
                                 "screenAvailLeft", "screenAvailTop",
                                 "screenColorDepth", "screenPixelDepth",
                                 "innerWidth", "innerHeight", "outerWidth",
                                 "outerHeight", "screenX", "screenY"])
def test_int_keys_reject_non_ints(key):
    for bad in ("1920", 1920.0, None, [], {}, 1920.5):
        with pytest.raises(TypeError, match="must be an int"):
            liv8.Page(environment={key: bad})


@pytest.mark.parametrize("key", ["hardwareConcurrency", "maxTouchPoints",
                                 "connectionRtt", "screenWidth",
                                 "screenHeight", "availWidth", "availHeight",
                                 "screenAvailLeft", "screenAvailTop",
                                 "screenColorDepth", "screenPixelDepth",
                                 "innerWidth", "innerHeight", "outerWidth",
                                 "outerHeight", "screenX", "screenY"])
def test_int_keys_reject_bool(key):
    # bool is a subclass of int in Python; a dimension must not silently accept it.
    for bad in (True, False):
        with pytest.raises(TypeError, match="must be an int"):
            liv8.Page(environment={key: bad})


def test_languages_validation():
    for bad in ([], ["en", 3], ["en", ""], "en-US", ("en-US",), None):
        with pytest.raises(TypeError, match="non-empty list of str"):
            liv8.Page(environment={"languages": bad})


@on_only
def test_languages_override_applied():
    with liv8.Page(environment={"languages": ["ja-JP"]}) as page:
        assert page.eval("navigator.languages.join(',')") == "ja-JP"


@pytest.mark.parametrize("key", ["devicePixelRatio", "connectionDownlink", "deviceMemory"])
def test_float_keys_reject_non_numbers(key):
    for bad in ("2.0", None, [], {}, True, False):
        with pytest.raises(TypeError, match="must be a real number"):
            liv8.Page(environment={key: bad})


def test_validation_happens_before_any_page_is_created():
    # A TypeError must be raised by the facade before native state exists, so no
    # partially-installed page can leak. Verified by the error type/message coming
    # from validation rather than from the native layer or the V8-link check.
    with pytest.raises(TypeError):
        liv8.Page(environment={"screenWidth": "wide"})
    # A valid page still constructs normally afterwards (no global state damaged).
    if v8_linked:
        with liv8.Page() as page:
            assert page.eval("screen.width") == EXPECTED_DEFAULTS["screenWidth"]


def test_validation_precedes_the_v8_link_check():
    # In a skeleton build Page() raises RuntimeError, but a bad environment must
    # still raise TypeError — validation runs first in both build modes.
    with pytest.raises(TypeError):
        liv8.Page(environment={"userAgent": 123})


# --- dispose() error paths --------------------------------------------------------

@on_only
def test_environment_reads_after_dispose_use_the_disposed_error_path():
    page = liv8.Page(environment=OVERRIDE)
    assert page.eval("navigator.userAgent") == OVERRIDE["userAgent"]
    page.dispose()
    for expression in ("navigator.userAgent", "navigator.webdriver", "screen.width",
                       "screen.availHeight", "devicePixelRatio", "innerWidth"):
        with pytest.raises(liv8.JSContextDisposedError):
            page.eval(expression)


@on_only
def test_load_after_dispose_still_raises():
    page = liv8.Page(environment=OVERRIDE)
    page.dispose()
    with pytest.raises(liv8.JSContextDisposedError):
        page.load("<html></html>", BASE)


@on_only
def test_get_default_environment_works_after_dispose():
    # It is a static template read, independent of any page's native state.
    page = liv8.Page(environment=OVERRIDE)
    page.dispose()
    assert page.get_default_environment() == EXPECTED_DEFAULTS
    assert liv8.Page.get_default_environment() == EXPECTED_DEFAULTS


@on_only
def test_dispose_is_still_idempotent_with_an_environment():
    page = liv8.Page(environment=OVERRIDE)
    page.dispose()
    page.dispose()
    assert page.disposed is True
