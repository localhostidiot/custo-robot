// SPDX-License-Identifier: GPL-3.0-only
#include "gcrt/frontend.hpp"
#include "gcrt/gx_starlet.hpp"
#include "gcrt/runtime.hpp"
#include "field_budget.hpp"
#include "fps_overlay.hpp"
#include "startup_menu.hpp"

#include <chrono>
#include <atomic>
#include <cinttypes>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#ifdef PORT_ZYPEROS_SAVES
void startup_settings_apply(const char* configuration_directory);
#endif

namespace {
bool trace_logic;
bool show_speed;
bool auto_resolution;
bool auto_shadows;
std::atomic<unsigned> auto_width{640};
frame_skip::AdaptiveGraphics scaler;

unsigned recommended_width() { return auto_width.load(std::memory_order_relaxed); }

void sample(std::uint64_t field) {
    constexpr std::uint32_t game_ticks = 0x8044f2a0;
    constexpr std::uint32_t scene = 0x80321d88;
    constexpr std::uint32_t substate = 0x80321d98;
    if (show_speed || auto_resolution || auto_shadows) {
        const auto mode = gcrt::read32(scene), phase = gcrt::read32(substate), ticks = gcrt::read32(game_ticks);
        if (show_speed) record_game_speed(mode, phase, ticks);
        if (auto_resolution || auto_shadows) {
            const unsigned old_width = scaler.width;
            const bool old_shadows = scaler.shadows_reduced;
            scaler.observe(frame_skip::graphics_activity(mode, phase), ticks, frame_skip::monotonic_ns(),
                           auto_resolution, auto_shadows);
            if (scaler.width != old_width) {
                auto_width.store(scaler.width, std::memory_order_relaxed);
                std::fprintf(stderr, "graphics: Auto selected %ux%u for 3D\n", scaler.width, scaler.width * 3 / 4);
            }
            if (scaler.shadows_reduced != old_shadows)
                std::fprintf(stderr, "graphics: Auto model shadows %s\n", scaler.shadows_reduced ? "off" : "restored");
        }
    }
    if (!trace_logic || field % 60 != 0) return;
    const auto time = std::chrono::steady_clock::now().time_since_epoch();
    const auto ns = std::chrono::duration_cast<std::chrono::nanoseconds>(time).count();
    std::fprintf(stderr, "logic: ns=%" PRId64 " vi=%" PRIu64 " ticks=%" PRIu32
                         " scene=%" PRIu32 " sub=%" PRIu32 " copies=%" PRIu64
                         " clock=%" PRIu32 " match-flags=%08" PRIx32 "\n",
                 std::int64_t(ns), field, gcrt::read32(game_ticks), gcrt::read32(scene),
                 gcrt::read32(substate), std::uint64_t(gcrt::gx_stats().display_copies),
                 gcrt::read32(0x80321db4), gcrt::read32(0x80321d40));
}
}

bool battle_skip_can_escalate() { return scaler.exhausted(auto_resolution, auto_shadows); }
bool auto_model_shadows_off() { return scaler.shadows_reduced; }

int main(int argc, char** argv) {
    if (argc > 4 && std::strcmp(argv[4], "--setup") == 0) {
        int start = 1;
        #ifdef PORT_ZYPEROS_SAVES
        if (std::getenv("ZY_STATE_FDS")) {
            startup_settings_apply(argv[3]);
            std::fprintf(stderr,"Checkpoint mode: using saved startup settings without extra SDL context\n");
        } else
        #endif
        start = startup_menu(argv[3]);
        if (start <= 0) return start < 0;
        for (int i = 4; i < argc; ++i) argv[i] = argv[i + 1];
        --argc;
    }
    gcrt::GameInfo game{"Custom Robo Starlet", 480, {}};
    // Versus animates both cameras with subpixel viewport edges.
    game.round_fractional_viewports = true;
    // NTSC has 59.94 VI fields per second. The guest still receives every field.
    game.fields_per_present = 2;
    const char* skip_setting = std::getenv("GCRT_FRAME_SKIP");
    const auto* battle_skip = std::getenv("GCRT_BATTLE_FRAME_SKIP");
    const auto* station_skip = std::getenv("GCRT_STATION_FRAME_SKIP");
    game.draw_rate = skip_setting && std::strcmp(skip_setting, "2") == 0 &&
         ((!battle_skip || std::strcmp(battle_skip, "0")) || (!station_skip || std::strcmp(station_skip, "0"))) ? 30 : 0;
    const auto enabled = [](const char* name) {
        const auto* value = std::getenv(name);
        return value && std::strcmp(value, "1") == 0;
    };
    trace_logic = enabled("GCRT_LOGIC_TRACE");
    show_speed = enabled("GCRT_SHOW_SPEED");
    const bool show_fps = enabled("GCRT_SHOW_FPS");
    const char* world_width = std::getenv("GCRT_WORLD_WIDTH");
    auto_resolution = false;
    const char* shadows = std::getenv("GCRT_MODEL_SHADOWS");
    auto_shadows = shadows && std::strcmp(shadows, "auto") == 0;
    if (auto_resolution) game.world_width = recommended_width;
    configure_performance_overlay(show_fps, show_speed);
    if (show_fps || show_speed) game.frame_overlay = draw_performance_overlay;
    if (trace_logic || show_speed || auto_resolution || auto_shadows) game.retrace = sample;
    return gcrt::run_frontend(game, argc, argv);
}
