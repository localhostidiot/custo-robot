// SPDX-License-Identifier: GPL-3.0-only
#include "startup_menu.hpp"

#include <SDL.h>
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>
#include <unistd.h>
#include <vector>

namespace {
enum Row { play, resolution, shadows, skip, transforms, show_fps, show_speed, rows };
// Preserve the preference indices written by earlier builds.
constexpr std::array<const char*, 6> widths{"640", "480", "320", "auto", "240", "160"};
constexpr std::array<unsigned, 2> width_order{0, 2};
struct Settings {
    int width = 0;
    int shadows = 1;
    int skip = 1;
    int transforms = 1;
    int fps = 0;
    int speed = 0;
};

constexpr const char* glyphs[] = {
    "0E111F1111", "1E111E111E", "0F1010100F", "1E1111111E", "1F101E101F", "1F101E1010",
    "0F1013110F", "11111F1111", "1F0404041F", "010101110E", "11121C1211", "101010101F",
    "111B151111", "1119151311", "0E1111110E", "1E111E1010", "0E1111150B", "1E111E1211",
    "0F100E011E", "1F04040404", "111111110E", "1111110A04", "1111151B11", "110A040A11",
    "110A040404", "1F0204081F",
    "0E1315110E", "040C04040E", "0E1106081F", "1E0106011E", "12121F0202",
    "1F101E011E", "0E101E110E", "1F02040808", "0E110E110E", "0E110F010E",
};

int nibble(char c) { return c <= '9' ? c - '0' : c - 'A' + 10; }
void label(SDL_Renderer* r, int x, int y, const char* text, int scale) {
    for (; *text; ++text, x += 6 * scale) {
        const char c = *text;
        const char* g = c >= 'A' && c <= 'Z' ? glyphs[c - 'A'] :
                        c >= '0' && c <= '9' ? glyphs[26 + c - '0'] : nullptr;
        if (!g) continue;
        for (int row = 0; row < 5; ++row) {
            const int bits = 16 * nibble(g[2 * row]) + nibble(g[2 * row + 1]);
            for (int col = 0; col < 5; ++col) {
                if (!(bits & (16 >> col))) continue;
                SDL_Rect pixel{x + col * scale, y + row * scale, scale, scale};
                SDL_RenderFillRect(r, &pixel);
            }
        }
    }
}
void draw(SDL_Renderer* r, int cursor, const Settings& s, bool save_error) {
    static const char* names[] = {"PLAY", "RENDER RESOLUTION", "MODEL SHADOWS", "FRAME SKIP", "FAST TRANSFORMS",
                                  "SHOW FPS", "SHOW SPEED"};
    static const char* sizes[] = {"640 X 480", "480 X 360", "320 X 240", "AUTO", "240 X 180", "160 X 120"};
    static const char* shadow_modes[] = {"OFF", "ON", "AUTO"};
    const auto flag = [](int value) { return value ? "ON" : "OFF"; };
    const char* values[] = {"", sizes[s.width], shadow_modes[s.shadows], flag(s.skip), flag(s.transforms), flag(s.fps), flag(s.speed)};
    SDL_SetRenderDrawColor(r, 15, 22, 32, 255);
    SDL_RenderClear(r);
    SDL_SetRenderDrawColor(r, 218, 235, 248, 255);
    label(r, 34, 26, "CUSTOM ROBO", 6);
    for (int i = 0; i < rows; ++i) {
        SDL_Rect band{28, 77 + 45 * i, 584, 39};
        if (cursor == i) SDL_SetRenderDrawColor(r, 22, 83, 114, 255);
        else SDL_SetRenderDrawColor(r, 26, 38, 52, 255);
        SDL_RenderFillRect(r, &band);
        SDL_SetRenderDrawColor(r, 235, 244, 251, 255);
        label(r, 42, band.y + 9, names[i], 4);
        label(r, 388, band.y + 9, values[i], 4);
    }
    SDL_SetRenderDrawColor(r, 170, 205, 221, 255);
    label(r, 34, 408, save_error ? "SETTINGS COULD NOT BE SAVED" : "NATIVE OR UPSTREAM HALF RES", 3);
    label(r, 34, 440, "A SELECT   B EXIT   LEFT RIGHT CHANGE", 2);
    SDL_RenderPresent(r);
}

Settings load(const std::string& path) {
    Settings saved;
    if (FILE* file = std::fopen(path.c_str(), "r")) {
        Settings read;
        if (std::fscanf(file, "%d %d %d %d %d %d", &read.width, &read.shadows, &read.skip, &read.transforms,
                        &read.fps, &read.speed) >= 4 &&
            read.width >= 0 && read.width < int(widths.size()) &&
            read.shadows >= 0 && read.shadows <= 2 &&
            std::max({read.skip, read.transforms, read.fps, read.speed}) <= 1 &&
            std::min({read.skip, read.transforms, read.fps, read.speed}) >= 0)
            saved = read;
        std::fclose(file);
    }
    if (saved.width != 0 && saved.width != 2) saved.width = saved.width == 1 ? 0 : 2;
    return saved;
}
bool save(const std::string& path, const Settings& s) {
    auto temporary = path + ".XXXXXX";
    const int fd = mkstemp(temporary.data());
    if (fd < 0) return false;
    FILE* file = fdopen(fd, "w");
    bool ok = false;
    if (file) {
        ok = std::fprintf(file, "%d %d %d %d %d %d\n", s.width, s.shadows, s.skip, s.transforms, s.fps, s.speed) > 0;
        ok = std::fclose(file) == 0 && ok;
    } else close(fd);
    if (ok && std::rename(temporary.c_str(), path.c_str()) == 0) return true;
    std::remove(temporary.c_str());
    return false;
}
void apply(const Settings& s) {
    setenv("GCRT_WORLD_WIDTH", widths[s.width], 1);
    const auto toggle = [](const char* name, int value) { setenv(name, value ? "1" : "0", 1); };
    constexpr const char* shadow_values[] = {"0", "1", "auto"};
    setenv("GCRT_MODEL_SHADOWS", shadow_values[s.shadows], 1);
    toggle("GCRT_STATION_FRAME_SKIP", s.skip);
    toggle("GCRT_BATTLE_FRAME_SKIP", s.skip);
    toggle("GCRT_MATRIX_FAST", s.transforms);
    toggle("GCRT_MATRIX_UPLOAD", s.transforms);
    toggle("GCRT_SHOW_FPS", s.fps);
    toggle("GCRT_SHOW_SPEED", s.speed);
}

int choose(const std::string& path) {
    using Window = std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)>;
    using Renderer = std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)>;
    using Controller = std::unique_ptr<SDL_GameController, decltype(&SDL_GameControllerClose)>;
    Window window(SDL_CreateWindow("Custom Robo settings", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED,
                                   640, 480, SDL_WINDOW_FULLSCREEN_DESKTOP), SDL_DestroyWindow);
    Renderer renderer(window ? SDL_CreateRenderer(window.get(), -1, 0) : nullptr, SDL_DestroyRenderer);
    if (!renderer || SDL_RenderSetLogicalSize(renderer.get(), 640, 480) < 0) return -1;
    std::vector<Controller> pads;
    const auto open_pad = [&](int index) {
        if (auto* pad = SDL_GameControllerOpen(index)) pads.emplace_back(pad, SDL_GameControllerClose);
    };
    // SDL queues a device-added event for each connected gamepad on initialization.
    Settings settings = load(path);
    int cursor = play;
    bool save_error = false;
    for (;;) {
        draw(renderer.get(), cursor, settings, save_error);
        SDL_Event event;
        if (!SDL_WaitEvent(&event)) return -1;
        if (event.type == SDL_QUIT) return 0;
        if (event.type == SDL_CONTROLLERDEVICEADDED) open_pad(event.cdevice.which);
        if (event.type == SDL_CONTROLLERDEVICEREMOVED)
            pads.erase(std::remove_if(pads.begin(), pads.end(), [&](const auto& pad) {
                return SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(pad.get())) == event.cdevice.which;
            }), pads.end());
        int key = SDLK_UNKNOWN;
        if (event.type == SDL_KEYDOWN) key = event.key.keysym.sym;
        if (event.type == SDL_CONTROLLERBUTTONDOWN) {
            switch (event.cbutton.button) {
                case SDL_CONTROLLER_BUTTON_DPAD_UP: key = SDLK_UP; break;
                case SDL_CONTROLLER_BUTTON_DPAD_DOWN: key = SDLK_DOWN; break;
                case SDL_CONTROLLER_BUTTON_DPAD_LEFT: key = SDLK_LEFT; break;
                case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: key = SDLK_RIGHT; break;
                case SDL_CONTROLLER_BUTTON_A: key = SDLK_RETURN; break;
                case SDL_CONTROLLER_BUTTON_B: key = SDLK_ESCAPE; break;
                default: break;
            }
        }
        if (key == SDLK_ESCAPE) return 0;
        if (key == SDLK_UP) cursor = (cursor + rows - 1) % rows;
        if (key == SDLK_DOWN) cursor = (cursor + 1) % rows;
        if (key == SDLK_RETURN && cursor == play) {
            if (save(path, settings)) { apply(settings); return 1; }
            save_error = true;
        }
        if (key != SDLK_LEFT && key != SDLK_RIGHT && key != SDLK_RETURN) continue;
        switch (cursor) {
            case resolution: {
                const auto position = std::find(width_order.begin(), width_order.end(), settings.width) - width_order.begin();
                const auto step = key == SDLK_LEFT ? width_order.size() - 1 : 1;
                settings.width = width_order[(position + step) % width_order.size()];
                break;
            }
            case shadows: settings.shadows = (settings.shadows + (key == SDLK_LEFT ? 2 : 1)) % 3; break;
            case skip: settings.skip ^= 1; break;
            case transforms: settings.transforms ^= 1; break;
            case show_fps: settings.fps ^= 1; break;
            case show_speed: settings.speed ^= 1; break;
        }
    }
}
} // namespace

#ifdef PORT_ZYPEROS_SAVES
void startup_settings_apply(const char* configuration_directory) {
    apply(load(std::string(configuration_directory) + "/startup-settings.conf"));
}
#endif

int startup_menu(const char* configuration_directory) {
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) != 0) {
        std::fprintf(stderr, "Startup menu: %s\n", SDL_GetError());
        return -1;
    }
    const int result = choose(std::string(configuration_directory) + "/startup-settings.conf");
    if (result < 0) std::fprintf(stderr, "Startup menu: %s\n", SDL_GetError());
    SDL_Quit();
    return result;
}
