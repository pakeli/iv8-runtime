"""XHR newTarget prototype lookup follows the captured browser behavior."""

import hashlib
import json
from pathlib import Path

import pytest

import liv8


pytestmark = pytest.mark.skipif(not getattr(liv8, "_v8_linked", False), reason="requires V8")
FIXTURES = Path(__file__).resolve().parent / "fixtures" / "xml_http_request"
BASE = "https://xhr-new-target.test/"


@pytest.fixture(scope="module")
def new_target_reference():
    source = (FIXTURES / "new_target_probe.js").read_bytes()
    reference = json.loads((FIXTURES / "chrome_new_target.json").read_text(encoding="utf-8"))
    assert reference["probe_sha256"] == hashlib.sha256(source).hexdigest()
    return source.decode("utf-8"), reference["result"]


@pytest.mark.parametrize("mode", ["prod", "debug"])
@pytest.mark.parametrize("loads", [0, 1, 2], ids=["before-load", "loaded", "reloaded"])
def test_xhr_new_target_lookup_and_native_brand_match_browser(new_target_reference, capsys, mode, loads):
    source, expected = new_target_reference
    with liv8.Page(mode=mode) as page:
        for unused_generation in range(loads):
            page.load("<html></html>", BASE)
        capsys.readouterr()
        actual = page.eval("JSON.stringify((" + source + ")())", name="xhr-new-target-probe.js")
        assert json.loads(actual) == expected
        output = capsys.readouterr().out
        if mode == "prod":
            assert output == ""
        else:
            assert "CALL window.XMLHttpRequest()" in output


@pytest.mark.parametrize("mode", ["prod", "debug"])
@pytest.mark.parametrize("reload", [False, True], ids=["first-generation", "reloaded"])
def test_xhr_proxy_prototype_is_not_revisited_by_logging_and_send_stays_inert(capsys, mode, reload):
    with liv8.Page(mode=mode) as page:
        page.load("<html></html>", BASE)
        if reload:
            page.load("<html></html>", BASE)
        capsys.readouterr()
        actual = page.eval("""(() => {
            const first = Object.create(XMLHttpRequest.prototype);
            const second = Object.create(XMLHttpRequest.prototype);
            let prototypeReads = 0;
            const target = new Proxy(function RequestTarget() {}, {
                get(original, key, receiver) {
                    if (key === 'prototype') {
                        prototypeReads++;
                        navigator.language;
                        return prototypeReads === 1 ? first : second;
                    }
                    return Reflect.get(original, key, receiver);
                }
            });
            const request = Reflect.construct(XMLHttpRequest, [], target);
            const opened = request.open('POST', '/never-requested') === undefined;
            const header = request.setRequestHeader('X-Probe', 'value') === undefined;
            const sent = request.send('payload') === undefined;
            return {prototypeReads, usesFirst: Object.getPrototypeOf(request) === first,
                opened, header, sent, readyState: request.readyState, status: request.status};
        })()""", to_py=True, name="xhr-prototype-logging.js")
        assert actual == {"prototypeReads": 1, "usesFirst": True, "opened": True,
                          "header": True, "sent": True, "readyState": 0, "status": 0}
        assert page.run_until_idle() is True
        output = capsys.readouterr().out
        if mode == "prod":
            assert output == ""
        else:
            assert output.count("GET navigator.language ->") == 1
            assert output.count("CALL window.XMLHttpRequest() -> <XMLHttpRequest>") == 1
            assert output.count('CALL XMLHttpRequest.send("payload") -> undefined') == 1


@pytest.mark.parametrize("mode", ["prod", "debug"])
def test_xhr_first_prototype_lookup_error_does_not_enter_constructor(capsys, mode):
    with liv8.Page(mode=mode) as page:
        capsys.readouterr()
        actual = page.eval("""(() => {
            const originalError = Error('prototype lookup failed');
            let reads = 0;
            const target = new Proxy(function RequestTarget() {}, {
                get(original, key, receiver) {
                    if (key === 'prototype') { reads++; throw originalError; }
                    return Reflect.get(original, key, receiver);
                }
            });
            try { Reflect.construct(XMLHttpRequest, [], target); }
            catch (caught) { return {sameError: caught === originalError, reads}; }
            return {sameError: false, reads};
        })()""", to_py=True)
        assert actual == {"sameError": True, "reads": 1}
        output = capsys.readouterr().out
        assert "CALL window.XMLHttpRequest(" not in output
        if mode == "prod":
            assert output == ""
