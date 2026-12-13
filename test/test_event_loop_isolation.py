"""Ownership and ordering across the optional Page event loops."""

import pytest

import liv8


pytestmark = pytest.mark.skipif(not liv8._v8_linked, reason="requires V8")


@pytest.mark.parametrize("mode", ["prod", "debug"])
def test_pending_work_belongs_to_one_page_generation(mode):
    with liv8.JSContext() as bare, liv8.Page(mode=mode) as first, liv8.Page(mode=mode) as second:
        bare.eval("globalThis.unpumped = true; Promise.resolve().then(() => unpumped = false)")
        assert bare.eval("""[
            typeof setTimeout, typeof requestAnimationFrame,
            typeof requestIdleCallback, typeof scheduler
        ]""", to_py=True) == ["undefined"] * 4

        for page in (first, second):
            page.load("<body></body>", "https://loop.test/")
            page.eval("""
                globalThis.events = [];
                queueMicrotask(() => events.push("job"));
                setTimeout(() => events.push("timer"), 16);
                requestAnimationFrame(timestamp => events.push(timestamp));
                requestIdleCallback(deadline => events.push(deadline.timeRemaining()));
                scheduler.postTask(() => events.push("task"), { delay: 3 });
            """)

        assert first.tick()
        assert first.eval("events", to_py=True) == ["job", 50]
        assert second.eval("events", to_py=True) == []

        # Replacing a generation discards its future work, even when another
        # Page has callbacks with the same handles and deadlines.
        first.load("<body></body>", "https://loop.test/")
        assert first.run_until_idle()
        assert first.event_loop_time_ms == 0
        assert first.eval("typeof events") == "undefined"

        # At the 16ms tie the timer runs before the animation frame.
        assert second.run_until_idle(max_steps=3) is False
        assert second.eval("events", to_py=True) == ["job", 50, "task", "timer"]
        assert second.event_loop_time_ms == 16
        assert second.tick()
        assert second.eval("events", to_py=True) == ["job", 50, "task", "timer", 16]
        assert second.tick() is False
        assert bare.eval("unpumped") is True
