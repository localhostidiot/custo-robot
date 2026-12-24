// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include "vi_credit.hpp"
#include <chrono>

namespace frame_skip {

constexpr std::uint32_t graphics_activity(std::uint32_t scene, std::uint32_t substate) {
    // The same gameplay scenes feed the speed meter and graphics policy.
    // Story battles can run without a ticking Versus clock.
    return (scene == 4 && substate == 2) || (scene == 8 && substate == 3) ? scene : 0;
}

inline std::uint64_t monotonic_ns() {
    return std::chrono::duration_cast<std::chrono::nanoseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
}

// For the station clock-driven scheduler, pace completed guest-loop work
// without rounding alternating workloads up to an additional whole VI field.
struct Deadline {
    bool active = false;
    std::uint32_t origin_tick = 0;
    std::uint64_t origin_ns = 0;

    std::uint64_t for_update(std::uint32_t tick, std::uint64_t now) {
        if (!active) {
            active = true;
            origin_tick = tick;
            origin_ns = now;
        }
        auto target = origin_ns + (tick - origin_tick) * vi_credit::Ledger::period;
        if (now > target && now - target > vi_credit::Ledger::period) {
            const auto dropped = now - target - vi_credit::Ledger::period;
            origin_ns += dropped;
            target += dropped;
        }
        return target;
    }
};

// The VS clock stays frozen during deployment. Different match types have
// different starting times, so use the first decrease to detect gameplay.
struct BattleClock {
    std::uint32_t timer = 0;
    bool running = false;

    bool observe(std::uint32_t remaining) {
        if (remaining == 0 || remaining > timer) running = false;
        else if (remaining < timer) running = true;
        timer = remaining;
        return running;
    }
};

constexpr bool untimed_battle_active(std::uint32_t scene, std::uint32_t phase, std::uint32_t rules) {
    constexpr std::uint32_t untimed = 0x40000000u;
    constexpr std::uint32_t deployment_complete = 0x20000000u;
    constexpr auto active_untimed = untimed | deployment_complete;
    return scene == 4 && phase == 2 && (rules & active_untimed) == active_untimed;
}

// Give each graphics setting two measurement windows. Hold the chosen step
// for the scene so the picture does not keep changing during combat.
struct AdaptiveGraphics {
    unsigned width = 640;
    bool shadows_reduced = false;
    unsigned slow_samples = 0;
    std::uint32_t activity = 0, last_tick = 0;
    std::uint64_t last_ns = 0;

    bool exhausted(bool resolution, bool shadows) const {
        return (!resolution || width == 240) && (!shadows || shadows_reduced);
    }

    void observe(std::uint32_t scene, std::uint32_t tick, std::uint64_t now, bool resolution, bool shadows) {
        if (scene != activity || !scene) {
            *this = {};
            activity = scene;
            last_tick = tick;
            last_ns = now;
            return;
        }
        if (exhausted(resolution, shadows) || now - last_ns < 1000000000) return;
        const auto ticks = tick - last_tick;
        const bool slow = ticks < 1000 && ticks * vi_credit::Ledger::period * 100 < (now - last_ns) * 96;
        slow_samples = slow ? slow_samples + 1 : 0;
        last_tick = tick;
        last_ns = now;
        if (slow_samples == 2) {
            if (resolution && width > 320) width = width == 640 ? 480 : 320;
            else if (shadows && !shadows_reduced) shadows_reduced = true;
            else if (resolution) width = 240;
            slow_samples = 0;
        }
    }
};

// If every-other-frame rendering cannot sustain the game clock, keep one
// image per three updates for the rest of the current battle.
struct BattleCadence {
    unsigned interval = 2;
    unsigned slow_windows = 0;
    std::uint32_t first_tick = 0;
    std::uint64_t first_ns = 0;

    bool observe(std::uint32_t tick, std::uint64_t now, bool contiguous) {
        if (interval == 3) return false;
        if (!contiguous) {
            first_tick = tick;
            first_ns = now;
            slow_windows = 0;
            return false;
        }
        const auto updates = tick - first_tick;
        if (updates < 48) return false;
        // Ignore a single slow window, such as a shader compiling mid-match.
        const bool slow = now - first_ns > updates * vi_credit::Ledger::period * 100 / 94;
        slow_windows = slow ? slow_windows + 1 : 0;
        first_tick = tick;
        first_ns = now;
        if (slow_windows < 2) return false;
        interval = 3;
        return true;
    }
};

} // namespace frame_skip
