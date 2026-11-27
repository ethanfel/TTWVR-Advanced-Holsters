#include "../Controls.h"
#include <cassert>
#include <initializer_list>
int main() {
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
