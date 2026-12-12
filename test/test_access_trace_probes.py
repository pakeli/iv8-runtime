"""Step 4: missing-property probes on HostObjects."""

from debug_log_capture import begin_debug_capture, end_debug_capture, read_debug_capture

import pytest

import liv8

v8_linked = getattr(liv8, "_v8_linked", False)
on_only = pytest.mark.skipif(not v8_linked, reason="requires a V8-linked build")

BASE = "https://access-probe.test/"
HTML = "<html><body><div id='app'>hello</div></body></html>"


def _load(page):
    page.load(HTML, BASE)


def _probes(page):
    return [
        event for event in read_debug_capture(page, clear=False)["events"]
        if event["operation"] == "get_probe"
    ]


@on_only
def test_missing_host_property_records_missing_probe():
    with liv8.Page() as page:
        _load(page)
        begin_debug_capture(page)
        assert page.eval("navigator.someMissingProperty === undefined",
                         name="probe.js") is True
        probes = _probes(page)
        assert len(probes) == 1
        probe = probes[0]
        assert probe["object_type"] == "navigator"
        assert probe["label"] == "navigator"
        assert probe["member"] == "someMissingProperty"
        assert probe["operation"] == "get_probe"
        assert probe["phase"] == "enter"
        assert probe["resolution"] == "missing"
        assert probe["source_kind"] == "eval"
        assert probe["resource_name"] == "probe.js"
        assert probe["generation"] == 2


@on_only
def test_existing_undefined_own_and_prototype_properties_are_not_missing():
    with liv8.Page() as page:
        _load(page)
        begin_debug_capture(page)
        assert page.eval("""
            navigator.custom = undefined;
            navigator.custom === undefined;
        """, name="probe.js") is True
        assert page.eval("""
            Object.setPrototypeOf(navigator, {fromPrototype: 123});
            navigator.fromPrototype === 123;
        """, name="probe.js") is True
        probes = [probe for probe in _probes(page)
                  if probe["member"] in ("custom", "fromPrototype")]
        assert probes == []


@on_only
def test_deleted_property_becomes_missing_again():
    with liv8.Page() as page:
        _load(page)
        begin_debug_capture(page)
        assert page.eval("""
            navigator.temporary = 1;
            delete navigator.temporary;
            navigator.temporary === undefined;
        """, name="probe.js") is True
        probes = [probe for probe in _probes(page)
                  if probe["member"] == "temporary"]
        assert [(probe["member"], probe["resolution"]) for probe in probes] == [
            ("temporary", "missing")], probes


@on_only
def test_has_in_enumeration_and_descriptors_do_not_probe():
    with liv8.Page() as page:
        _load(page)
        begin_debug_capture(page)
        assert page.eval("""
            ('notThere' in navigator);
            navigator.hasOwnProperty('notThere');
            Object.keys(navigator);
            Object.getOwnPropertyDescriptor(navigator, 'notThere');
            true;
        """, name="probe.js") is True
        assert _probes(page) == [], _probes(page)


@on_only
def test_missing_symbols_are_distinct_from_out_of_scope_numeric_reads():
    with liv8.Page() as page:
        _load(page)
        begin_debug_capture(page)
        page.eval("navigator[Symbol('probe')]; navigator[12345];",
                  name="probe.js")
        probe, = _probes(page)
        assert (probe["member"], probe["member_kind"], probe["resolution"]) == (
            "Symbol(probe)", "symbol", "missing")


@on_only
def test_trace_off_and_on_preserve_missing_lookup_behavior():
    with liv8.Page() as page:
        _load(page)
        expression = """
            [navigator.neverThere === undefined,
             'neverThere' in navigator,
             navigator.hasOwnProperty('neverThere')].join(',')
        """
        assert page.eval(expression) == "true,false,false"
        begin_debug_capture(page)
        assert page.eval(expression) == "true,false,false"
        end_debug_capture(page)
        assert page.eval(expression) == "true,false,false"


@on_only
def test_missing_method_reference_probes_then_throws_on_call():
    with liv8.Page() as page:
        _load(page)
        begin_debug_capture(page)
        with pytest.raises(liv8.JSError):
            page.eval("navigator.notAFunction();", name="probe.js")
        probes = _probes(page)
        assert [(probe["member"], probe["resolution"]) for probe in probes] == [
            ("notAFunction", "missing")]
        assert page.eval("typeof navigator.notAFunction") == "undefined"


@on_only
def test_existing_native_getter_is_a_get_not_a_probe():
    with liv8.Page() as page:
        _load(page)
        begin_debug_capture(page)
        assert page.eval("navigator.userAgent.length > 0") is True
        events = read_debug_capture(page, clear=False)["events"]
        assert [(event["object_type"], event["member"], event["operation"])
                for event in events] == [
            ("window", "navigator", "get"),
            ("navigator", "userAgent", "get"),
        ]
        assert events[0]["value_summary"] == "host_object"
        assert events[0]["object_id"] != events[1]["object_id"]


@on_only
def test_probe_object_selection_and_batch():
    with liv8.Page() as page:
        _load(page)
        begin_debug_capture(page, select_types=["document"])
        page.eval("navigator.firstMissing; document.secondMissing;",
                  name="probe.js")
        report = read_debug_capture(page, clear=False)
        assert [(event["object_type"], event["member"], event["resolution"])
                for event in report["events"]] == [
            ("document", "secondMissing", "missing")]
        assert report["dropped_events"] == 0


@on_only
def test_probe_generation_and_identity_follow_page_generation():
    with liv8.Page() as page:
        _load(page)
        begin_debug_capture(page)
        page.eval("navigator.oneMissing;", name="probe.js")
        first = _probes(page)[0]
        page.load(HTML, BASE)
        page.eval("navigator.oneMissing;", name="probe.js")
        probes = [probe for probe in _probes(page)
                  if probe["member"] == "oneMissing"]
        assert len(probes) == 2, _probes(page)
        assert probes[0]["generation"] == 2
        assert probes[1]["generation"] == 3
        assert probes[0]["object_id"] != probes[1]["object_id"]
        assert probes[1]["resolution"] == "missing"
