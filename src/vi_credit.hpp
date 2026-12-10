// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cstdint>

namespace vi_credit {
// The console's NTSC VI works at 60000/1001 fields/s. No banking or catch-up
// bursts: one original game-loop wait can consume at most the latest real field.
struct Ledger {
    static constexpr std::uint64_t period = 16683334ull;
    bool initialized = false;
    std::uint32_t consumed = 0;
    std::uint64_t last_ns = 0;

    void finish(std::uint32_t field, std::uint64_t now) {
        initialized = true;
        consumed = field;
        last_ns = now;
    }
    bool available(std::uint32_t field, std::uint64_t now) const {
        const auto delta = field - consumed;
        return initialized && delta >= 1 && delta <= 8 && now >= last_ns &&
               now-last_ns >= period && now-last_ns <= 8*period;
    }
};
}
