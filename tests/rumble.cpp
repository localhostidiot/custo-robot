// SPDX-License-Identifier: GPL-3.0-only
#include "starlet/host/controllers.hpp"

#include <SDL.h>
#include <atomic>
#include <chrono>
#include <dlfcn.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <thread>
#include <vector>

using namespace starlet::host;

namespace {

void require(bool ok, const char* why) {
    if (!ok) {
        std::fprintf(stderr, "rumble: %s\n", why);
        std::exit(1);
    }
}

#if SDL_VERSION_ATLEAST(2, 24, 0)
struct Motor {
    bool supported = true;
    std::atomic<bool> hold{false}, entered{false}, released{false};
    using Request = std::pair<unsigned, unsigned>;
    std::vector<Request> calls;
};
void SDLCALL virtual_update(void* userdata) {
    auto& motor = *static_cast<Motor*>(userdata);
    if (!motor.hold.exchange(false)) return;
    motor.entered = true;
    const auto deadline = std::chrono::steady_clock::now()+std::chrono::seconds(2);
    while (!motor.released.load() && std::chrono::steady_clock::now()<deadline)
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
}
int SDLCALL virtual_rumble(void* userdata, Uint16 low, Uint16 high) {
    auto& motor = *static_cast<Motor*>(userdata);
    motor.calls.emplace_back(low, high);
    return motor.supported ? 0 : -1;
}

int virtual_controllers() {
    using Attach = int(SDLCALL*)(const SDL_VirtualJoystickDesc*);
    using Detach = int(SDLCALL*)(int);
    auto attach = reinterpret_cast<Attach>(dlsym(RTLD_DEFAULT, "SDL_JoystickAttachVirtualEx"));
    auto detach = reinterpret_cast<Detach>(dlsym(RTLD_DEFAULT, "SDL_JoystickDetachVirtual"));
    if (!attach || !detach) return 77;
    require(SDL_Init(SDL_INIT_GAMECONTROLLER) == 0, "SDL init");
    // Do not operate real controllers while testing.
    if (SDL_NumJoysticks() != 0) { SDL_Quit(); return 77; }
    auto create = [&](Motor& motor) {
        SDL_VirtualJoystickDesc desc{};
        desc.version = SDL_VIRTUAL_JOYSTICK_DESC_VERSION;
        desc.type = SDL_JOYSTICK_TYPE_GAMECONTROLLER;
        desc.naxes = SDL_CONTROLLER_AXIS_MAX;
        desc.nbuttons = SDL_CONTROLLER_BUTTON_MAX;
        desc.name = "Starlet virtual rumble controller";
        desc.userdata = &motor;
        desc.Rumble = virtual_rumble;
        desc.Update = virtual_update;
        auto index = attach(&desc);
        require(index >= 0, "attach virtual controller");
        return SDL_JoystickGetDeviceInstanceID(index);
    };
    auto remove = [&](SDL_JoystickID id) {
        for (int i = 0; i < SDL_NumJoysticks(); ++i) {
            if (SDL_JoystickGetDeviceInstanceID(i) == id) { require(detach(i) == 0, "detach virtual controller"); return; }
        }
        require(false, "virtual controller missing");
    };
    constexpr Motor::Request on{65535, 65535}, off{0, 0};
    Motor first, second, replacement;
    second.supported = false;
    auto a = create(first), b = create(second);
    {
        Controllers pads(2);
        pads.update();
        require(pads.state(0).connected && pads.state(1).connected, "two controllers assigned");
        pads.rumble(3, true);
        require(first.calls.empty() && second.calls.empty(), "invalid slot ignored");
        pads.rumble(0, true);
        require(first.calls == std::vector<Motor::Request>{on} && second.calls.empty(), "motor routed to slot 0");
        pads.rumble(0, false);
        require(first.calls.back() == off, "stop routed to slot 0");
        pads.rumble(1, true);
        auto count = second.calls.size();
        require(count == 1, "unsupported motor attempted once");
        pads.rumble(1, true);
        pads.update();
        require(second.calls.size() == count, "unsupported motor not retried");
        std::thread start([&]{ pads.rumble(0, true); });
        start.join();
        count = first.calls.size();
        SDL_Delay(800);
        for (unsigned i = 0; i < 4; ++i) pads.update();
        require(first.calls.back() == on && first.calls.size() == count, "800ms stalled frame does not stop or restart motor");
        std::thread stop([&]{ pads.rumble(0, false); });
        stop.join();
        require(first.calls.back() == off, "worker thread stops motor");
        pads.rumble(0, true);
        remove(a);
        pads.update();
        require(!pads.state(0).connected && pads.state(1).connected, "slot survives detach");
        pads.rumble(0, true);
        a = create(replacement);
        pads.update();
        require(pads.state(0).connected && replacement.calls.empty(), "replacement starts stopped");
        pads.rumble(0, true);
        require(replacement.calls == std::vector<Motor::Request>{on}, "replacement receives new guest command");
        std::thread shutdown([&]{ pads.stop_rumble(); });
        shutdown.join();
        require(replacement.calls.back() == off, "quit watcher explicit stop");
        count = replacement.calls.size();
        pads.rumble(0, true);
        pads.update();
        require(replacement.calls.size() == count, "shutdown prevents further starts");
    }
    remove(a);
    remove(b);
    Motor destruction;
    a = create(destruction);
    {
        Controllers pads;
        pads.update();
        pads.rumble(0, true);
        require(destruction.calls.back() == on, "motor active before destruction");
    }
    require(destruction.calls.back() == off, "destructor explicitly stops motor");
    remove(a);
    Motor stalled;
    a = create(stalled);
    {
        Controllers pads;
        pads.update(); pads.rumble(0, true);
        stalled.hold = true;
        std::atomic<bool> prompt{false};
        std::thread quit([&]{
            const auto deadline = std::chrono::steady_clock::now()+std::chrono::seconds(2);
            while (!stalled.entered.load() && std::chrono::steady_clock::now()<deadline)
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
            auto before = std::chrono::steady_clock::now();
            pads.stop_rumble();
            prompt = std::chrono::steady_clock::now()-before < std::chrono::milliseconds(500);
            stalled.released = true;
        });
        pads.update(); quit.join();
        require(stalled.entered.load() && prompt.load(), "legacy quit hook does not block while SDL update stalled");
        require(stalled.calls.back() == off, "recovering update stops pending motor");
    }
    remove(a);
    SDL_Quit();
    std::puts("rumble virtual controllers: per-slot routing, stop, 800ms stall, worker threads, unsupported, hotplug, shutdown, destruction");
    return 0;
}
#else
int virtual_controllers() { return 77; }
#endif

} // namespace

int main() { return virtual_controllers(); }
