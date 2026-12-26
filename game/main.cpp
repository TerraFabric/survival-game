#include "engine/gfx/device.h"
#include "engine/platform/clock.h"
#include "engine/platform/window.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <string>
#include <thread>

namespace {
void run(int maxFrames) {
    engine::Window window("Survival game", 1440, 810); // 480x270 at 3x
    engine::gfx::Device device(engine::Window::glFunction);
    std::printf("%s\n", device.description().c_str());

    engine::FixedClock clock(60);
    long long updates = 0;
    int frames = 0;

    while (window.pumpEvents()) {
        // 1. Update the world, in fixed steps.
        for (int steps = clock.advance(); steps > 0; --steps) {
            ++updates; // the simulation goes here
        }

        // 2. Draw it. A minimized window has nothing to draw and vsync no longer slows us down.
        if (window.minimized()) {
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        } else {
            device.clear(window.width(), window.height(), 0.10f, 0.16f, 0.24f);
            window.present();
        }
        if (++frames == maxFrames) break;
    }
    std::printf("%d frames, %lld updates\n", frames, updates);
}
} // namespace

// game [--frames N]    N: quit by itself after N frames, for automated checks
int main(int argc, char** argv) {
    const int maxFrames = argc == 3 && std::string(argv[1]) == "--frames" ? std::atoi(argv[2]) : 0;
    try {
        run(maxFrames);
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
        return 1;
    }
    return 0;
}
