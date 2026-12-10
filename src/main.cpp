// SPDX-License-Identifier: GPL-3.0-only
#include "gcrt/frontend.hpp"
#include "gcrt/gx_starlet.hpp"
#include "gcrt/runtime.hpp"

#include <chrono>
#include <cinttypes>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace {
void sample(std::uint64_t field) {
    if (field % 60 != 0) return;
    constexpr std::uint32_t game_ticks = 0x8044f2a0;
    constexpr std::uint32_t scene = 0x80321d88;
    constexpr std::uint32_t substate = 0x80321d98;
    const auto time = std::chrono::steady_clock::now().time_since_epoch();
    const auto ns = std::chrono::duration_cast<std::chrono::nanoseconds>(time).count();
    std::fprintf(stderr, "logic: ns=%" PRId64 " vi=%" PRIu64 " ticks=%" PRIu32
                 " scene=%" PRIu32 " sub=%" PRIu32 " copies=%" PRIu64 "\n",
                 std::int64_t(ns), field, gcrt::read32(game_ticks), gcrt::read32(scene),
                 gcrt::read32(substate), std::uint64_t(gcrt::gx_stats().display_copies));
}
}

int main(int argc, char** argv) {
    gcrt::GameInfo game{"Custom Robo Starlet", 480, {}};
    // Versus animates both cameras with subpixel viewport edges.
    game.round_fractional_viewports = true;
    // NTSC has 59.94 VI fields per second. The guest still receives every field.
    game.fields_per_present = 2;
    const auto* trace = std::getenv("GCRT_LOGIC_TRACE");
    if (trace && std::strcmp(trace, "1") == 0) game.retrace = sample;
    return gcrt::run_frontend(game, argc, argv);
}
