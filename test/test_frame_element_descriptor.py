"""Chrome-derived configurable frameElement accessor contract."""
import json
from pathlib import Path

import pytest

import liv8
from debug_log_capture import begin_debug_capture, read_debug_capture

pytestmark = pytest.mark.skipif(not getattr(liv8, '_v8_linked', False), reason='requires V8')
FIXTURE = Path(__file__).parent / 'fixtures' / 'frame_element_descriptor'


@pytest.mark.parametrize('mode', ['prod', 'debug'])
def test_browser_descriptor_receiver_and_redefinition(mode):
    expected = json.loads((FIXTURE / 'chrome.json').read_text())['browser']
    with liv8.Page(mode=mode) as page:
        page.load('<html><body></body></html>', 'https://example.test/')
        observed = json.loads(page.eval('JSON.stringify((' + (FIXTURE / 'probe.js').read_text() + ')())'))
        # Playwright's JSON bridge serializes undefined object values as null;
        # JSON.stringify omits them. Preserve that representational distinction.
        observed['descriptor'].setdefault('writable', None)
        assert observed == expected


def test_descriptor_inspection_does_not_invoke_native_getter():
    with liv8.Page() as page:
        page.eval('globalThis.savedFrameGetter=Object.getOwnPropertyDescriptor(globalThis,"frameElement").get')
        begin_debug_capture(page)
        assert page.eval('Object.getOwnPropertyDescriptor(globalThis,"frameElement").get === savedFrameGetter')
        frame_events = [e for e in read_debug_capture(page)['events'] if e['member'] == 'frameElement']
        assert [(e['object_type'], e['operation']) for e in frame_events] == [
            ('window', 'get_own_property_descriptor')
        ]
        begin_debug_capture(page)
        assert page.eval('frameElement') is None
        events = [e for e in read_debug_capture(page)['events'] if e['member'] == 'frameElement']
        assert len(events) == 1 and events[0]['operation'] == 'get'


def test_replacement_deletion_and_new_generation():
    with liv8.Page() as page:
        page.eval('Object.defineProperty(globalThis,"frameElement",{get(){return 17;},configurable:true})')
        assert page.eval('frameElement') == 17
        assert page.eval('delete globalThis.frameElement')
        assert page.eval('Object.hasOwn(globalThis,"frameElement")') is False
        page.load('<html><body></body></html>', 'https://example.test/')
        assert page.eval('frameElement') is None
        assert page.eval('Object.getOwnPropertyDescriptor(globalThis,"frameElement").configurable')
        assert page.eval('Object.getOwnPropertyDescriptor(globalThis,"top").configurable') is False
