// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <cstdint>

void configure_performance_overlay(bool fps, bool speed);
void record_game_speed(std::uint32_t scene, std::uint32_t substate, std::uint32_t tick);
void draw_performance_overlay(int width, int height);
