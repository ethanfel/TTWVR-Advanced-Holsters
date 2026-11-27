#include "../Controls.h"
#include <cassert>
#include <initializer_list>
int main() {
    holsters::Touch touch[2];
    constexpr unsigned interval = 32;
    auto sample = [&](int hand, int slot, unsigned now) {
        touch[hand].locate(slot, now);
        return touch[hand].poll(true, now, interval);
    };
    assert(sample(0, 7, 10) == 7 && sample(1, -1, 10) == -1);
    assert(sample(0, 7, 20) == -1 && sample(1, 3, 20) == 3);
    for (unsigned now = 42; now <= 1002; now += interval) {
        assert(sample(0, 7, now) == 7);
        assert(sample(0, 7, now + 1) == -1);
        assert(sample(1, -1, now) == -1);
    }
    assert(sample(0, 4, 1010) == -1 && sample(0, 4, 1034) == 4);
    assert(sample(0, -1, 1035) == -1 && sample(0, 4, 1036) == 4);
    assert(touch[0].poll(false, 1037, interval) == -1);
    assert(touch[0].poll(true, 1080, interval) == -1);
    assert(sample(0, 4, 1081) == 4);
    assert(touch[0].poll(true, 1231, interval) == -1);
    assert(touch[0].poll(true, 1270, interval) == -1);
    // The legacy backend can refresh rapidly, including across a tick-count wrap.
    holsters::Touch legacy;
    legacy.locate(2, 0xfffffffd);
    assert(legacy.poll(true, 0xfffffffd, 5) == 2);
    assert(legacy.poll(true, 0, 5) == -1);
    assert(legacy.poll(true, 2, 5) == 2);
    for (int drawing : {0, 1}) {
        holsters::Hand hands[2];
        auto &h = hands[drawing];
        h.sample(true, 0, 0, true);
        h.sample(true, .8f, 0, true);
        assert(h.selected() && !h.mute);
        h.sample(true, .8f, .8f, true);
        assert(h.selected() && h.mute && !hands[1 - drawing].selected());
        h.sample(true, 0, .8f, false);
        assert(h.selected() && !h.mute);
        h.sample(true, .9f, .9f, true);
        assert(h.selected() && !h.mute);
        h.sample(true, 0, 0, false);
        assert(!h.selected());
        h.sample(true, 0, .8f, true);
        h.sample(true, .8f, .8f, true);
        assert(!h.selected() && !h.mute);
        h.sample(false, 0, 0, false);
        h.sample(true, .8f, .8f, false);
        assert(!h.selected());
        h.sample(true, .8f, 0, false);
        h.sample(true, .8f, .8f, false);
        assert(h.selected() && !h.mute);
        h.sample(true, .8f, .8f, true);
        assert(!h.mute);
    }
}
