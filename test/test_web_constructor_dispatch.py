"""Cross-interface dispatch checks for the native Page constructor factory."""

import pytest

import liv8


pytestmark = pytest.mark.skipif(not liv8._v8_linked, reason="requires V8")


@pytest.fixture(params=["prod", "debug"])
def page(request):
    with liv8.Page(mode=request.param) as current:
        current.load("<html></html>", "https://dispatch.test/")
        yield current


# Check a native operation or stored value in addition to the prototype.
# Replacing a fragment's prototype alone cannot provide these receivers.
@pytest.mark.parametrize("name,length,arguments,check", [
    ("Document", 0, "[]", "value.nodeType === 9 && value !== document"),
    ("EventTarget", 0, "[]", "value.dispatchEvent(new Event('ok'))"),
    ("Text", 0, "['text']", "value.nodeType === 3 && value.nodeValue === 'text'"),
    ("Comment", 0, "['note']", "value.nodeType === 8 && value.nodeValue === 'note'"),
    ("DocumentFragment", 0, "[]", "value.nodeType === 11 && value.ownerDocument === document"),
    ("DOMParser", 0, "[]", "value.parseFromString('<p>x</p>', 'text/html').nodeType === 9"),
    ("XMLHttpRequest", 0, "[]", "value.upload instanceof XMLHttpRequestUpload"),
    ("DOMError", 1, "['CustomError']", "value.name === 'CustomError'"),
    ("DOMException", 0, "['reason', 'AbortError']", "value.name === 'AbortError'"),
    ("ClipboardItem", 1, "[{'text/plain': 'text'}]", "value.types[0] === 'text/plain'"),
    ("MediaMetadata", 0, "[{title: 'song'}]", "value.title === 'song'"),
    ("PresentationRequest", 1, "['/cast']", "value.onconnectionavailable === null"),
    ("DOMRect", 0, "[2, 3]", "value.x === 2"),
    ("DOMRectReadOnly", 0, "[4, 5]", "value.y === 5"),
    ("Observable", 1, "[() => {}]", "value.take(1) instanceof Observable"),
    ("AbortController", 0, "[]", "value.signal instanceof AbortSignal"),
    ("PerformanceMark", 1, "['mark']", "value.name === 'mark'"),
    ("PerformanceObserver", 1, "[() => {}]", "value.takeRecords().length === 0"),
    ("TaskController", 0, "[{priority: 'background'}]", "value.signal.priority === 'background'"),
    ("TaskPriorityChangeEvent", 2, "['change', {previousPriority: 'background'}]",
     "value.previousPriority === 'background'"),
])
def test_factory_preserves_native_state_and_constructor_contract(page, name, length, arguments, check):
    result = page.eval(f"""(() => {{
        const ctor = globalThis['{name}'];
        const args = {arguments};
        let error;
        try {{ Reflect.apply(ctor, undefined, args); }}
        catch (caught) {{ error = caught; }}
        class Subclass extends ctor {{}}
        let reads = 0;
        const target = new Proxy(Subclass, {{
            get(original, key, receiver) {{
                if (key === "prototype") reads++;
                return Reflect.get(original, key, receiver);
            }}
        }});
        const value = Reflect.construct(ctor, args, target);
        return [ctor.name, ctor.length, error?.name, error?.message,
                Object.getPrototypeOf(value) === Subclass.prototype, {check}, reads];
    }})()""", to_py=True)
    assert result[:-1] == [
        name, length, "TypeError",
        f"Failed to construct '{name}': Please use the 'new' operator, "
        "this DOM object constructor cannot be called as a function.",
        True, True,
    ]
    # The interfaces with receiver reuse must never execute a user getter twice.
    if name not in {"Document", "EventTarget", "Text", "Comment", "DocumentFragment", "DOMParser"}:
        assert result[-1] == 1


def test_factory_preserves_exceptions_and_illegal_constructors_across_reload(page):
    for url in ["https://dispatch.test/first", "https://dispatch.test/second"]:
        page.load("", url)
        assert page.eval("""(() => {
            const marker = {};
            const input = {toString() { throw marker; }};
            const caught = callback => {
                try { callback(); } catch (error) { return error; }
            };
            return [
                caught(() => new Text(input)) === marker,
                caught(() => new DOMException(input)) === marker,
                caught(() => new Node())?.message,
                caught(() => Node())?.message,
                Worker.length,
                caught(() => new Worker('worker.js'))?.name,
                new DocumentFragment().nodeType,
            ];
        })()""", to_py=True) == [
            True, True, "Failed to construct 'Node': Illegal constructor",
            "Illegal constructor", 1, "NotSupportedError", 11,
        ]
