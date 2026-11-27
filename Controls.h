// SPDX-License-Identifier: GPL-3.0-only
#pragma once

namespace holsters {
// Each controller owns its modifier. A partial release never changes a draw.
struct Hand {
    bool trigger{}, grip{}, alternate{}, mute{}, eligible{};
    void sample(bool tracked, float triggerValue, float gripValue, bool hovering) {
        if (!tracked) {
            *this = {};
            return;
        }
        bool pressed = triggerValue >= (trigger ? .35f : .55f);
        bool grabbed = gripValue >= (grip ? .35f : .55f);
        if (!grabbed) {
            eligible = true;
            alternate = false;
        }
        if (eligible && grabbed && !grip) {
            alternate = pressed;
            if (pressed && hovering)
                mute = true;
        }
        if (!pressed)
            mute = false;
        trigger = pressed;
        grip = grabbed;
    }
    bool selected() const { return grip ? alternate : trigger; }
};
} // namespace holsters
