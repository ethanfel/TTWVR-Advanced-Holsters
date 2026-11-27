// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cstdint>

namespace holsters {
// Refresh short, self-expiring haptics only while this hand has fresh contact.
struct Touch {
    int slot = -1;
    std::uint32_t sampled{}, lastPulse{};
    bool vibrating{};

    void locate(int nearest, std::uint32_t now) {
        slot = nearest;
        sampled = now;
    }
    int poll(bool tracked, std::uint32_t now, std::uint32_t interval) {
        if (!tracked || now - sampled >= 150) {
            *this = {};
            return -1;
        }
        if (slot < 0) {
            vibrating = false;
            return -1;
        }
        if (vibrating && now - lastPulse < interval)
            return -1;
        vibrating = true;
        lastPulse = now;
        return slot;
    }
};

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
