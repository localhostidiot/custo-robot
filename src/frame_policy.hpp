// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include "gcrt/runtime.hpp"
#include "room_geometry.hpp"
#include <cstdlib>
#include <cstring>

namespace frame_skip {

enum class Scene { none, station, combat };

inline constexpr std::uint32_t outer_lr = 0x8000569c;
inline constexpr std::uint32_t game_tick = 0x8044f2a0;
inline constexpr std::uint32_t guest_thread = 0x800000e4;

inline bool owns_update(const gc_ctx* context) {
    return context->lr == outer_lr && context->r[13] == 0x804543c0 && context == gcrt::current_context();
}

inline bool station() {
    return gcrt::read32(0x80321d88) == 8 && gcrt::read32(0x80321d98) == 3;
}

inline Scene alternating_scene() {
    static const bool enabled = [] {
        const auto* setting = std::getenv("GCRT_FRAME_SKIP");
        return setting && std::strcmp(setting, "2") == 0;
    }();
    static const bool station_skip = [] {
        const auto* setting = std::getenv("GCRT_STATION_FRAME_SKIP");
        return setting && std::strcmp(setting, "1") == 0;
    }();
    static const bool battle_skip = [] {
        const auto* setting = std::getenv("GCRT_BATTLE_FRAME_SKIP");
        return setting && std::strcmp(setting, "1") == 0;
    }();
    if (!enabled) return Scene::none;
    if (battle_skip && gcrt::read32(0x80321d88) == 4 && gcrt::read32(0x80321d98) == 2) {
        // The full timer is held during split-screen deployment after LAUNCH.
        const auto timer = gcrt::read32(0x80321db4);
        if (timer > 0 && timer <= 7200) return Scene::combat;
    }
    if (station_skip && station() && room_geometry::matches(gcrt::phys(0), gcrt::kRamSize))
        return Scene::station;
    return Scene::none;
}

void mark_frame(gc_ctx* context, Scene scene);

} // namespace frame_skip
