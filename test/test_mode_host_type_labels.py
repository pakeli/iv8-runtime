"""Concrete native host types in mode output, without extra JS inspection."""

import pytest

import liv8
from liv8._trace_format import format_access_trace
from debug_log_capture import begin_debug_capture, read_debug_capture


BASE = "https://host-type.test/"
HTML = "<html><body><div id='item'></div></body></html>"
native = pytest.mark.skipif(not liv8._v8_linked, reason="requires V8-linked build")


def report(event):
    return {"events": [event], "coverage": {"string_capture": "full"}}


@pytest.mark.parametrize("kind,type_name,expected", [
    ("host_object", "HTMLDocument", "<HTMLDocument>"),
    ("host_object", "HTMLDivElement", "<HTMLDivElement>"),
    ("host_object", "", "<HostObject>"),
    ("host_object", None, "<HostObject>"),
    ("host_object", 3, "<HostObject>"),
    ("object", "HTMLDocument", "<Object>"),
    ("host_object", "Bad\nType", '<HostObject: "Bad\\nType">'),
])
def test_formatter_uses_only_valid_captured_host_metadata(kind, type_name, expected):
    event = {"operation": "get", "label": "window", "member": "document",
             "outcome": "returned", "value_summary": kind, "value_type": type_name}
    assert format_access_trace(report(event)) == "GET window.document -> " + expected


def test_argument_type_metadata_is_optional_and_position_preserving():
    event = {"operation": "call", "label": "hostProbe", "member": "echo",
             "outcome": "returned", "argument_count": 3,
             "argument_summaries": ["number:1", "host_object", "host_object"],
             "argument_types": ["", "HTMLDivElement", "Navigator"],
             "return_summary": "host_object", "return_type": "HTMLDivElement"}
    assert format_access_trace(report(event)) == "CALL hostProbe.echo(1, <HTMLDivElement>, <Navigator>) -> <HTMLDivElement>"
    event["argument_types"] = None
    assert "echo(1, <HostObject>, <HostObject>)" in format_access_trace(report(event))


@native
def test_cookie_and_nested_host_output(capsys):
    with liv8.Page(mode="debug") as page:
        page.load(HTML, BASE)
        capsys.readouterr()
        assert page.eval("document.cookie") == ""
        assert capsys.readouterr().out.splitlines() == [
            "[<eval>:1:1] GET window.document -> <HTMLDocument>", '[<eval>:1:10] GET document.cookie -> ""']
        page.eval("document.querySelector('#item'); navigator; location; crypto.subtle")
        output = capsys.readouterr().out
        for expected in ['CALL document.querySelector("#item") -> <HTMLDivElement>',
                         "GET window.navigator -> <Navigator>",
                         "GET window.location -> <Location>",
                         "GET crypto.subtle -> <SubtleCrypto>"]:
            assert expected in output


@native
def test_argument_return_setter_and_intrinsic_receiver_metadata(capsys):
    with liv8.Page(mode="debug") as page:
        page.load(HTML, BASE)
        capsys.readouterr()
        page.eval("hostProbe.echo(document.body, 1, navigator);window.opener=document.body;Object.prototype.toString.call(document)")
        output = capsys.readouterr().out
        assert "CALL hostProbe.echo(<HTMLBodyElement>, 1, <Navigator>) -> <HTMLBodyElement>" in output
        assert "SET window.opener = <HTMLBodyElement>" in output
        assert "CALL Object.prototype.toString.call(<HTMLDocument>)" in output


@native
def test_type_labels_do_not_read_js_metadata_or_unwrap_proxies(capsys):
    with liv8.Page(mode="debug") as page:
        page.load(HTML, BASE)
        page.eval("""
          globalThis.typeTouches=0;
          globalThis.realHost=document.querySelector('#item');
          for(const key of ['constructor','name',Symbol.toStringTag])
            Object.defineProperty(realHost,key,{configurable:true,get(){typeTouches++;throw new Error('metadata getter')}});
          globalThis.hostProxy=new Proxy(realHost,{get(){typeTouches++;throw Error('proxy get')},
            getPrototypeOf(){typeTouches++;throw Error('proxy prototype')},
            getOwnPropertyDescriptor(){typeTouches++;throw Error('proxy descriptor')}});
          globalThis.counterfeit=Object.create(HTMLDivElement.prototype);
          const revocable=Proxy.revocable({},{});globalThis.revokedHostProxy=revocable.proxy;revocable.revoke();
        """)
        capsys.readouterr()
        page.eval("hostProbe.echo(realHost);hostProbe.echo(hostProxy);hostProbe.echo(counterfeit);hostProbe.echo(revokedHostProxy)")
        output = capsys.readouterr().out
        assert "CALL hostProbe.echo(<HTMLDivElement>) -> <HTMLDivElement>" in output
        assert output.count("CALL hostProbe.echo(<Object>) -> <Object>") == 3
        assert page.eval("typeTouches") == 0


@native
def test_native_type_survives_prototype_changes_and_subclasses(capsys):
    with liv8.Page(mode="debug") as page:
        page.load(HTML, BASE)
        page.eval("globalThis.markSubclass=class Renamed extends PerformanceMark{};globalThis.altered=document.createElement('div');Object.setPrototypeOf(altered,null)")
        capsys.readouterr()
        page.eval("hostProbe.echo(altered);hostProbe.echo(new markSubclass('x'))")
        output = capsys.readouterr().out
        assert "CALL hostProbe.echo(<HTMLDivElement>) -> <HTMLDivElement>" in output
        assert "CALL hostProbe.echo(<PerformanceMark>) -> <PerformanceMark>" in output


@native
def test_captured_types_do_not_retain_ephemeral_hosts():
    with liv8.Page(mode="debug") as page:
        page.load(HTML, BASE)
        begin_debug_capture(page)
        page.eval("setTimeout(()=>hostProbe.echo(new PerformanceMark('async')),0)")
        page.run_until_idle()
        events = read_debug_capture(page)["events"]
        call = next(e for e in events if e["member"] == "echo" and e["operation"] == "call")
        assert call["return_summary"] == "host_object"
        assert call["return_type"] == "PerformanceMark"
        assert call["argument_types"] == ["PerformanceMark"]
        page._native.collect_garbage_for_testing()
        assert page._native.ephemeral_host_object_count() == 0
        assert "<PerformanceMark>" in format_access_trace(report(call))


@native
def test_prod_remains_silent_and_unknown_hosts_keep_fallback(capsys):
    with liv8.Page(mode="debug") as page:
        page.load(HTML, BASE)
        capsys.readouterr()
        page.eval("hostProbe.echo(hostProbe)")
        assert "CALL hostProbe.echo(<HostObject>) -> <HostObject>" in capsys.readouterr().out
    with liv8.Page(mode="prod") as page:
        page.load(HTML, BASE)
        page.eval("document.cookie;document.querySelector('#item')")
        assert capsys.readouterr().out == ""
