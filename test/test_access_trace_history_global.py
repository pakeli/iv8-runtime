"""Window.history is an observable entry before any History member is read."""

from debug_log_capture import begin_debug_capture, end_debug_capture, read_debug_capture

import pytest

import liv8


pytestmark = pytest.mark.skipif(not getattr(liv8, "_v8_linked", False), reason="requires V8")


def test_exact_history_entry_read_survives_stop_and_formats_as_text():
    with liv8.Page() as page:
        begin_debug_capture(page)
        value = page.eval('window.history')
        assert value.context_alive
        end_debug_capture(page)
        report = read_debug_capture(page, format='text')
        assert report.splitlines() == [
            '[<eval>:1:1] GET window.window -> <Object>',
            '[<eval>:1:8] GET window.history -> <History>',
        ]


def test_history_parent_and_child_reads_have_distinct_completed_events():
    with liv8.Page() as page:
        begin_debug_capture(page)
        assert page.eval('window.history.length', name='history-entry.js') == 1
        events = read_debug_capture(page)['events']
        assert [(event['object_type'], event['label'], event['member'], event['operation']) for event in events] == [
            ('window', 'window', 'window', 'get'),
            ('window', 'window', 'history', 'get'),
            ('history', 'history', 'length', 'get'),
        ]
        assert events[0]['value_summary'] == 'object'
        assert events[1]['value_summary'] == 'host_object'
        assert all(event['outcome'] == 'returned' for event in events)
        assert all(event['resource_name'] == 'history-entry.js' for event in events)
        assert events[0]['object_id'] == events[1]['object_id']
        assert events[1]['object_id'] != events[2]['object_id']


def test_history_entry_selection_and_call_only_watch_contract():
    with liv8.Page() as page:
        page.watch_apis(['window.history'])
        begin_debug_capture(page, select_types=['window'])
        assert page.eval('window.history.length') == 1
        assert [(event['member'], event['operation']) for event in read_debug_capture(page)['events']] == [
            ('window', 'get'), ('history', 'get'),
        ]
        assert page.read_watch_api_hits() == []
        begin_debug_capture(page, select_types=['history'])
        assert page.eval('window.history.length') == 1
        assert [(event['member'], event['operation']) for event in read_debug_capture(page)['events']] == [('length', 'get')]


def test_history_entry_shape_identity_and_receiver_exception_are_preserved():
    with liv8.Page() as page:
        begin_debug_capture(page)
        assert page.eval('''(() => {
            const descriptor = Object.getOwnPropertyDescriptor(window, 'history');
            return history === window.history && descriptor.enumerable && descriptor.configurable &&
                descriptor.set === undefined && descriptor.get.name === 'get history' &&
                descriptor.get.length === 0 && !Object.hasOwn(descriptor.get, 'prototype') &&
                Function.prototype.toString.call(descriptor.get) === 'function get history() { [native code] }';
        })()''')
        read_debug_capture(page)
        with pytest.raises(liv8.JSError) as caught:
            page.eval("Object.getOwnPropertyDescriptor(window, 'history').get.call({})")
        assert caught.value.name == 'TypeError'
        events = read_debug_capture(page)['events']
        assert [(event['member'], event['operation'], event['outcome']) for event in events] == [
            ('window', 'get', 'returned'),
            ('history', 'get_own_property_descriptor', 'returned'),
            ('history', 'get', 'threw'),
        ]
        assert events[2]['exception_name'] == 'TypeError'


def test_history_entry_trace_uses_new_generation_and_stops_recording():
    with liv8.Page() as page:
        begin_debug_capture(page)
        page.eval('window.history', name='before.js')
        first = read_debug_capture(page)['events'][0]
        page.load('<html><body></body></html>', 'https://history-entry.test/')
        read_debug_capture(page)
        page.eval('window.history', name='after.js')
        second = read_debug_capture(page)['events'][0]
        assert second['generation'] == first['generation'] + 1
        assert second['object_id'] != first['object_id']
        end_debug_capture(page)
        page.eval('window.history')
        assert read_debug_capture(page)['events'] == []
