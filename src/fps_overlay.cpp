// SPDX-License-Identifier: GPL-3.0-only
#include "fps_overlay.hpp"
#include "field_budget.hpp"

#include <GLES3/gl31.h>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>

namespace {
constexpr int badge_width = 108;
constexpr int badge_height = 23;
constexpr GLuint digits[] = {075557, 026227, 071747, 071717, 055711, 074717, 074757, 071111, 075757, 075717};
constexpr GLuint dash = 000700;
bool show_fps, show_speed;
std::atomic<std::uint64_t> game_progress;
constexpr char vertex_source[] = R"(#version 310 es
out vec2 uv;
void main() {
    uv = vec2((gl_VertexID << 1) & 2, gl_VertexID & 2);
    gl_Position = vec4(uv * 2.0 - 1.0, 0.0, 1.0);
}
)";
constexpr char fragment_source[] = R"(#version 310 es
precision highp float;
precision highp int;
in vec2 uv;
uniform highp uint glyphs[8];
out vec4 color;
void main() {
    ivec2 pixel = ivec2(vec2(108.0, 23.0) * vec2(uv.x, 1.0 - uv.y)) - ivec2(6, 4);
    bool ink = false;
    if (pixel.x >= 0 && pixel.x < 96 && pixel.y >= 0 && pixel.y < 15) {
        ivec2 cell = pixel / 3;
        int col = cell.x % 4;
        int bit = (4 - cell.y) * 3 + 2 - col;
        ink = col < 3 && (glyphs[cell.x / 4] & (1u << uint(bit))) != 0u;
    }
    color = ink ? vec4(0.96, 0.97, 0.98, 1.0) : vec4(0.04, 0.06, 0.09, 1.0);
}
)";

GLuint compile(GLenum type, const char* source) {
    const GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);
    GLint ready = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ready);
    if (ready) return shader;
    glDeleteShader(shader);
    return 0;
}

GLuint make_program() {
    const GLuint vertex = compile(GL_VERTEX_SHADER, vertex_source);
    const GLuint fragment = compile(GL_FRAGMENT_SHADER, fragment_source);
    GLuint program = 0;
    if (vertex && fragment) {
        program = glCreateProgram();
        glAttachShader(program, vertex);
        glAttachShader(program, fragment);
        glLinkProgram(program);
        GLint ready = GL_FALSE;
        glGetProgramiv(program, GL_LINK_STATUS, &ready);
        if (!ready) {
            glDeleteProgram(program);
            program = 0;
        }
    }
    glDeleteShader(vertex);
    glDeleteShader(fragment);
    if (!program) std::fprintf(stderr, "Could not initialize the FPS overlay\n");
    return program;
}

void draw_badge(int x, int y, GLint uniform, const GLuint (&glyphs)[8]) {
    glViewport(x, y, badge_width, badge_height);
    glUniform1uiv(uniform, 8, glyphs);
    glDrawArrays(GL_TRIANGLES, 0, 3);
}
} // namespace

void configure_performance_overlay(bool fps, bool speed) {
    show_fps = fps;
    show_speed = speed;
}

void record_game_speed(std::uint32_t scene, std::uint32_t substate, std::uint32_t tick) {
    // These gameplay loops run at the NTSC field rate. Loading and menus can
    // intentionally update at other rates, so leave the speed estimate blank there.
    const auto active = frame_skip::graphics_activity(scene, substate);
    game_progress.store(active ? (std::uint64_t(active) << 32) | tick : 0, std::memory_order_relaxed);
}

void draw_performance_overlay(int width, int height) {
    // This hook runs once per new image on Starlet's GL presentation thread.
    // Consecutive VI fields that reuse an image never reach it.
    const int badges = int(show_fps) + int(show_speed);
    if (width < badges * (badge_width + 4) + 12 || height < badge_height + 12) return;
    static const GLuint program = make_program();
    if (!program) return;
    static const GLint glyph_uniform = glGetUniformLocation(program, "glyphs[0]");
    using Clock = std::chrono::steady_clock;
    const auto now = Clock::now();
    static auto start = now;
    static unsigned frames = 0;
    static int fps_tenths = -1;
    static int speed_percent = -1;
    static unsigned speed_samples = 0;
    const auto progress = game_progress.load(std::memory_order_relaxed);
    static std::uint64_t speed_start_progress = progress;
    static auto speed_start = now;
    if ((progress >> 32) != (speed_start_progress >> 32)) {
        speed_start = now;
        speed_start_progress = progress;
        speed_percent = -1;
        speed_samples = 0;
    }
    const double speed_seconds = std::chrono::duration<double>(now - speed_start).count();
    if (progress && speed_seconds >= 1.0) {
        const auto ticks = std::uint32_t(progress) - std::uint32_t(speed_start_progress);
        constexpr double target_updates = 60000.0 / 1001.0;
        speed_percent = ticks < 1000 ? std::clamp(int(std::lround(100 * ticks / (target_updates * speed_seconds))), 0, 999) : -1;
        if (speed_percent >= 0 && ++speed_samples % 5 == 0)
            std::fprintf(stderr, "game speed: %d%% (scene=%llu)\n", speed_percent,
                         static_cast<unsigned long long>(progress >> 32));
        speed_start = now;
        speed_start_progress = progress;
    }
    ++frames;
    const double seconds = std::chrono::duration<double>(now - start).count();
    if (seconds >= 1.0) {
        fps_tenths = std::clamp(int(std::lround(10 * (frames - 1) / seconds)), 0, 999);
        start = now;
        frames = 1;
    }
    // Starlet has already bound the display framebuffer and set fullscreen GL state.
    glUseProgram(program);
    int x = 12;
    const int y = height - 12 - badge_height;
    if (show_fps) {
        const GLuint glyphs[] = {
            074744, 075744, 074717, 0,
            fps_tenths < 0 ? dash : fps_tenths < 100 ? 0u : digits[fps_tenths / 100],
            fps_tenths < 0 ? dash : digits[fps_tenths / 10 % 10],
            000002, fps_tenths < 0 ? dash : digits[fps_tenths % 10],
        };
        draw_badge(x, y, glyph_uniform, glyphs);
        x += badge_width + 4;
    }
    if (show_speed) {
        const GLuint glyphs[] = {
            074717, 075744, 065556, 0,
            speed_percent < 0 ? dash : speed_percent < 100 ? 0u : digits[speed_percent / 100],
            speed_percent < 0 ? dash : speed_percent < 10 ? 0u : digits[speed_percent / 10 % 10],
            speed_percent < 0 ? dash : digits[speed_percent % 10], 051245,
        };
        draw_badge(x, y, glyph_uniform, glyphs);
    }
}
