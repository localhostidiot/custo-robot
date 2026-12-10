// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include "vi_credit.hpp"

namespace frame_skip {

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

} // namespace frame_skip
