// SPDX-License-Identifier: GPL-3.0-only
#include "field_budget.hpp"
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

static void expect(bool ok, const char* check) {
    if (!ok) {
        std::fprintf(stderr, "FAIL: %s\n", check);
        std::abort();
    }
}

int main() {
    constexpr auto period = vi_credit::Ledger::period;
    constexpr auto origin = 5 * period;
    constexpr std::uint32_t first_tick = UINT32_MAX - 200;
    constexpr std::uint32_t update_count = 600;
    frame_skip::Deadline deadline;
    std::uint64_t now = origin;
    expect(deadline.for_update(first_tick, now) == origin, "first update starts immediately");

    // The normal station path alternates a rendered update and a lighter update.
    // Start near the guest counter's limit so the workload also crosses rollover.
    for (std::uint32_t update = 1; update <= update_count; ++update) {
        now += (update & 1u) ? 23500000 : 9000000;
        const auto target = deadline.for_update(first_tick + update, now);
        expect(target == origin + update * period, "update stays on the station clock");
        now = std::max(now, target);
        if (!(update & 1u)) expect(now == target, "each pair finishes in two field periods");
    }

    now += 20 * period;
    constexpr std::uint32_t next_tick = first_tick + update_count + 1;
    expect(deadline.for_update(next_tick, now) == now - period, "long stall leaves one period of debt");
    expect(deadline.for_update(next_tick + 1, now) == now, "the next update catches up");
    expect(deadline.for_update(next_tick + 2, now) == now + period, "regular pacing resumes");

    deadline = {};
    expect(deadline.for_update(10, now) == now, "re-entering the station starts a new clock");

    std::puts("PASS: station pacing, bounded catch-up, re-entry and game tick rollover");
}
