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

    frame_skip::BattleCadence battle;
    const auto measure = [&](unsigned start, unsigned length, std::uint64_t update_ns) {
        for (unsigned i = start; i < start + length; ++i) {
            now += update_ns;
            battle.observe(first_tick + i, now, i != 0);
        }
    };
    measure(0, 97, period);
    expect(battle.interval == 2, "full-speed battle keeps every other render");
    measure(97, 48, period * 5 / 4);
    expect(battle.interval == 2, "one slow window does not change the render interval");
    measure(145, 48, period);
    measure(193, 48, period * 5 / 4);
    expect(battle.interval == 2, "a recovery clears the slow-window count");
    measure(241, 48, period * 5 / 4);
    expect(battle.interval == 3, "sustained slowdown reduces rendering across tick rollover");
    measure(289, 120, period);
    expect(battle.interval == 3, "the render rate stays stable until the battle ends");
    battle = {};
    expect(battle.interval == 2, "a new battle starts at the normal render interval");

    frame_skip::BattleClock clock;
    expect(!clock.observe(10800) && !clock.observe(10800), "2v2 deployment leaves rendering on");
    expect(clock.observe(10799) && clock.observe(10799), "2v2 frame skipping starts when the clock begins");
    expect(clock.observe(7200), "2v2 remains active at the single-battle starting time");
    expect(!clock.observe(0), "a match at zero returns to normal rendering");
    expect(!clock.observe(7200) && !clock.observe(7200), "single-battle deployment also leaves rendering on");
    expect(clock.observe(7199), "single-battle frame skipping starts with its clock");
    expect(!clock.observe(7200), "restarting the match resets the clock gate");

    expect(!frame_skip::untimed_battle_active(4, 0, 0x61c00076), "a stale match flag does not activate the intro");
    expect(!frame_skip::untimed_battle_active(4, 1, 0x41c00076), "the referee's cube countdown renders normally");
    expect(!frame_skip::untimed_battle_active(4, 2, 0x41c00076), "the referee's robots must finish deploying");
    expect(frame_skip::untimed_battle_active(4, 2, 0x61c00076), "untimed combat starts with a frozen clock");
    expect(!frame_skip::untimed_battle_active(4, 2, 0x21c00076), "timed combat still uses the clock");
    expect(!frame_skip::untimed_battle_active(4, 3, 0x61c00076), "untimed results render normally");
    expect(!frame_skip::untimed_battle_active(8, 3, 0x61c00076), "returning to Story clears the battle gate");

    frame_skip::AdaptiveGraphics scaler;
    expect(frame_skip::graphics_activity(4, 1) == 0, "the cube countdown stays out of Auto");
    expect(frame_skip::graphics_activity(4, 2) == 4, "Auto can sample battle gameplay without a match clock");
    expect(frame_skip::graphics_activity(8, 3) == 8, "Auto can sample station exploration");
    const auto window = [&](unsigned seconds, std::uint32_t ticks) {
        scaler.observe(frame_skip::graphics_activity(4, 2), ticks, seconds * 1001000000ull, true, true);
    };
    window(0, 0);
    window(1, 60);
    expect(scaler.width == 640, "normal speed starts and stays at native resolution");
    window(2, 100);
    expect(scaler.width == 640, "one slow sample leaves the resolution alone");
    window(3, 140);
    expect(scaler.width == 480, "sustained slowdown lowers the render resolution");
    window(4, 180);
    window(5, 220);
    expect(scaler.width == 320 && !scaler.shadows_reduced, "shadows remain on through the first two resolution steps");
    window(6, 260);
    window(7, 300);
    expect(scaler.width == 320 && scaler.shadows_reduced, "Auto reduces shadows before lowering to 240");
    window(8, 340);
    window(9, 380);
    expect(scaler.width == 240 && scaler.exhausted(true, true), "Auto stops at 240 before escalating frame skip");
    scaler.observe(0, 0, 10010000000ull, true, true);
    expect(scaler.width == 640 && !scaler.shadows_reduced, "leaving gameplay restores resolution and shadows");
    scaler.observe(8, 0, 0, false, true);
    scaler.observe(8, 42, 1001000000, false, true);
    scaler.observe(8, 89, 2002000000, false, true);
    expect(scaler.width == 640 && scaler.shadows_reduced, "Auto shadows work with a fixed resolution");

    std::puts("PASS: paced updates, bounded catch-up, tick rollover and adaptive battle frame skipping");
}
