#include "engine/application.h"
#include "platform/debug_ui.h"
#include "platform/window.h"
#include <algorithm>

Application::Application(const char* title, int width, int height, WindowPlace place, Graphics graphics)
    : window(std::make_unique<Window>(title, width, height, place)), debugUi(std::make_unique<DebugUi>(*window)) {
    graphics.fullscreen = place == WindowPlace::Fullscreen;
    scenes.graphics = applied = graphics;
    window->setVsync(graphics.vsync);
    applyGraphics();
}

Application::~Application() = default;

void Application::applyGraphics() {
    const Graphics& wanted = scenes.graphics;
    if (wanted.fullscreen != applied.fullscreen) window->setFullscreen(wanted.fullscreen);
    if (wanted.vsync != applied.vsync) window->setVsync(wanted.vsync);
    renderer.shadows = wanted.shadows;
    renderer.edgeLines = wanted.edgeLines;
    Ui::extraScale = wanted.interfaceSize;
    applied = wanted;
}

void Application::run(std::unique_ptr<Scene> firstScene) {
    scenes.change(std::move(firstScene));

    Uint64 last = SDL_GetTicksNS();
    while (running) {
        Uint64 now = SDL_GetTicksNS();
        float seconds = (now - last) / 1e9f;
        last = now;

        handleEvents();
        debugUi->newFrame(); // from here until present(), a scene can make ImGui windows
        scenes.update(debugUi->leftOver(input), std::min(seconds, 0.1f)); // no huge jump after the game was paused, such as while dragging the window
        if (scenes.isQuitting()) break;
        applyGraphics();

        scenes.render(renderer);
        renderer.present(window->width(), window->height());
        debugUi->present();
        window->swap();

        if (!applied.vsync && applied.mostFrames > 0) { // wait for the rest of the time that this frame may take
            const Uint64 end = now + SDL_NS_PER_SECOND / applied.mostFrames, done = SDL_GetTicksNS();
            if (done < end) SDL_DelayPrecise(end - done);
        }
    }
}

void Application::handleEvents() {
    input.newFrame({window->width(), window->height()});
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_EVENT_QUIT)
            running = false;
        if (event.type == SDL_EVENT_KEY_DOWN && event.key.scancode == SDL_SCANCODE_F11 && !event.key.repeat)
            scenes.graphics.fullscreen = !scenes.graphics.fullscreen;
        input.handleEvent(event);
        debugUi->handleEvent(event);
    }
}
