"""Native observer behavior derived from Chrome plus the explicit offline profile."""

import hashlib
import json
from pathlib import Path

import pytest

import liv8


pytestmark = pytest.mark.skipif(not getattr(liv8, "_v8_linked", False), reason="requires V8")
FIXTURE = Path(__file__).parent / "fixtures" / "performance_observer"


def result(page, source):
    return json.loads(page.eval("JSON.stringify(" + source + ")"))


@pytest.fixture(params=["prod", "debug"])
def page(request):
    with liv8.Page(mode=request.param) as value:
        value.load("<!doctype html><body></body>", "https://reference.test/")
        yield value


def test_chrome_shape_errors_and_option_order(page):
    reference = json.loads((FIXTURE / "chrome.json").read_text())
    probe = (FIXTURE / "probe.js").read_bytes()
    assert hashlib.sha256(probe).hexdigest() == reference["probe_sha256"]
    assert result(page, probe.decode()) == reference["result"]


def test_truthful_supported_profile(page):
    assert result(page, "PerformanceObserver.supportedEntryTypes") == ["mark", "measure"]
    assert page.eval("Object.isFrozen(PerformanceObserver.supportedEntryTypes)") is True
    page.eval("new PerformanceObserver(() => {throw Error('unexpected')}).observe({type:'resource'})")
    page.run_until_idle(max_steps=10)


def test_delivery_is_a_task_with_sorted_stable_entries_and_identity(page):
    page.eval("""
        globalThis.calls = [];
        globalThis.observer = new PerformanceObserver(function(list, self, options) {
            calls.push({names: list.getEntries().map(e => e.name),
                marks: list.getEntriesByType('mark').map(e => e.name),
                named: list.getEntriesByName('late', 'mark')[0] === late,
                sameEntry: list.getEntriesByName('late')[0] === late,
                self: self === observer && this === observer,
                options, tag: Object.prototype.toString.call(list)});
        });
        observer.observe({entryTypes:['mark', 'measure']});
        globalThis.late = performance.mark('late', {startTime:50});
        performance.mark('early', {startTime:2});
        performance.mark('early-equal', {startTime:2});
        performance.measure('measure', {start:1, end:3});
    """)
    assert page.eval("calls.length") == 0
    page.run_jobs()
    assert page.eval("calls.length") == 0
    assert page.tick() is True
    assert result(page, "calls") == [{
        "names": ["measure", "early", "early-equal", "late"],
        "marks": ["early", "early-equal", "late"], "named": True,
        "sameEntry": True, "self": True, "options": {"droppedEntriesCount": 0},
        "tag": "[object PerformanceObserverEntryList]",
    }]
    page.eval("performance.mark('next')")
    page.tick()
    assert result(page, "calls[1].options") == {}


def test_take_records_keeps_insertion_order_and_drains_queue(page):
    page.eval("""
        globalThis.calls=0;
        globalThis.observer=new PerformanceObserver(()=>calls++);
        observer.observe({type:'mark'});
        performance.mark('late',{startTime:90});
        performance.mark('early',{startTime:1});
        performance.clearMarks();
    """)
    assert result(page, "observer.takeRecords().map(e=>e.name)") == ["late", "early"]
    assert result(page, "observer.takeRecords()") == []
    page.run_until_idle(max_steps=5)
    assert page.eval("calls") == 0


def test_buffered_single_observations_stack_and_keep_pending_entries(page):
    page.eval("""
        performance.mark('before', {startTime:7});
        performance.measure('measurement', {start:1,end:2});
        globalThis.observer=new PerformanceObserver(()=>{});
        observer.observe({type:'mark',buffered:true});
        observer.observe({type:'measure',buffered:true});
        performance.mark('after');
    """)
    assert result(page, "observer.takeRecords().map(e=>e.name)") == ["before", "measurement", "after"]
    page.eval("observer.observe({type:'mark',buffered:true})")
    assert result(page, "observer.takeRecords().map(e=>e.name)") == ["before", "after"]


def test_multiple_observation_replaces_filter_not_queued_records(page):
    page.eval("""
        globalThis.observer=new PerformanceObserver(()=>{});
        observer.observe({entryTypes:['mark']}); performance.mark('old');
        observer.observe({entryTypes:['measure']}); performance.mark('excluded');
        performance.measure('included',{start:0,end:1});
    """)
    assert result(page, "observer.takeRecords().map(e=>e.name)") == ["old", "included"]


def test_disconnect_clears_pending_and_allows_reobserve_same_mode(page):
    page.eval("""
        globalThis.calls=0;globalThis.observer=new PerformanceObserver(()=>calls++);
        observer.observe({type:'mark'});performance.mark('discarded');observer.disconnect();
        performance.mark('unobserved');
    """)
    page.run_until_idle(max_steps=5)
    assert page.eval("calls") == 0
    page.eval("observer.observe({type:'measure'});performance.mark('ignored');performance.measure('kept',{start:0,end:1})")
    assert result(page, "observer.takeRecords().map(e=>e.name)") == ["kept"]


def test_callback_error_does_not_block_later_observers(page):
    page.capture_async_errors(True)
    page.eval("""
        globalThis.calls=[];
        new PerformanceObserver(()=>{calls.push('first');throw Error('observer failure')}).observe({type:'mark'});
        new PerformanceObserver(()=>calls.push('second')).observe({type:'mark'});
        performance.mark('x');
    """)
    page.run_until_idle(max_steps=5)
    assert result(page, "calls") == ["first", "second"]
    errors = page.read_async_errors()["errors"]
    assert any(error["message"] == "observer failure" and error["kind"] == "performance_observer"
               for error in errors)


def test_reentrant_registration_and_callback_entries(page):
    page.eval("""
        globalThis.calls=[];
        globalThis.first=new PerformanceObserver(list=>{
            calls.push(list.getEntries().map(e=>e.name));
            first.disconnect();
            new PerformanceObserver(list=>calls.push(list.getEntries().map(e=>e.name))).observe({type:'mark'});
            performance.mark('nested');
        });
        first.observe({type:'mark'});performance.mark('initial');
    """)
    page.run_until_idle(max_steps=5)
    assert result(page, "calls") == [["initial"], ["nested"]]


def test_user_conversion_and_original_exception(page):
    assert result(page, """(() => {
        const marker={};const observer=new PerformanceObserver(()=>{});
        let original=false;
        try {observer.observe({get entryTypes(){throw marker}})}catch(e){original=e===marker}
        observer.observe({entryTypes:new Set(['mark','mark'])});performance.mark('once');
        return {original,count:observer.takeRecords().length};
    })()""") == {"original": True, "count": 1}


def test_chrome_iterator_conversion_exception_does_not_close_generator(page):
    # Chrome 158 reference: {closed: 0, original: true}, even for a generator
    # with a finally block. Do not invent IteratorClose on this binding path.
    assert result(page, """(() => {
        let closed=0;const marker={};const observer=new PerformanceObserver(()=>{});
        try {observer.observe({entryTypes:{*[Symbol.iterator](){
            try {yield {[Symbol.toPrimitive](){throw marker}}} finally {closed++}
        }}})} catch(error) {return {closed,original:error===marker}}
    })()""") == {"closed": 0, "original": True}


def test_constructor_reuses_new_target_prototype_and_native_brand(page):
    assert result(page, """(() => {
        let reads=0;const proto={};
        const Target=new Proxy(function(){},{get(t,k,r){if(k==='prototype'){reads++;return proto}return Reflect.get(t,k,r)}});
        const observer=Reflect.construct(PerformanceObserver,[()=>{}],Target);
        PerformanceObserver.prototype.observe.call(observer,{type:'mark'});
        performance.mark('native');
        return {reads,proto:Object.getPrototypeOf(observer)===proto,
            count:PerformanceObserver.prototype.takeRecords.call(observer).length};
    })()""") == {"reads": 1, "proto": True, "count": 1}


def test_entry_list_keeps_snapshot_after_clear_and_filters(page):
    page.eval("""
        globalThis.list;
        new PerformanceObserver(value=>list=value).observe({entryTypes:['mark','measure']});
        performance.mark('same',{startTime:2});performance.measure('same',{start:0,end:1});
    """)
    page.run_until_idle(max_steps=5)
    page.eval("performance.clearMarks();performance.clearMeasures()")
    assert result(page, "list.getEntriesByName('same').map(e=>e.entryType)") == ["measure", "mark"]
    assert result(page, "list.getEntriesByName('same','absent')") == []
    assert result(page, "list.getEntriesByType('mark').map(e=>e.name)") == ["same"]
    for source in ("list.getEntriesByName()", "list.getEntriesByType()"):
        with pytest.raises(liv8.JSError, match="1 argument required"):
            page.eval(source)


def test_page_and_load_generation_isolation(page):
    page.eval("new PerformanceObserver(()=>{throw Error('stale callback')}).observe({type:'mark'});performance.mark('old')")
    page.load("<html><body></body></html>", "https://reference.test/")
    page.capture_async_errors(True)
    page.run_until_idle(max_steps=5)
    assert page.read_async_errors()["errors"] == []
    with liv8.Page() as other:
        other.eval("globalThis.observer=new PerformanceObserver(()=>{});observer.observe({type:'mark'})")
        page.eval("performance.mark('only-first')")
        assert result(other, "observer.takeRecords()") == []


def test_disconnected_callback_cycles_are_collectible(page):
    page._native.collect_garbage_for_testing()
    baseline = page._native.ephemeral_host_object_count()
    page.eval("""
        for(let i=0;i<100;i++) {
            const observer=new PerformanceObserver(()=>observer.disconnect());
        }
    """)
    page._native.collect_garbage_for_testing()
    assert page._native.ephemeral_host_object_count() == baseline


def test_active_observer_survives_gc_and_disconnect_releases_it(page):
    page.eval("""
        globalThis.calls=0;
        (()=>{const observer=new PerformanceObserver(()=>{calls++;observer.disconnect()});
            observer.observe({type:'mark'});})();
    """)
    page._native.collect_garbage_for_testing()
    page.eval("performance.mark('retained')")
    page.run_until_idle(max_steps=5)
    assert page.eval("calls") == 1
    page.eval("performance.clearMarks()")
    page._native.collect_garbage_for_testing()
    assert page._native.ephemeral_host_object_count() == 0
