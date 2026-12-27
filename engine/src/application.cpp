#include "engine/application.h"
#include "platform/window.h"
#include <algorithm>

Application::Application(const char* title, int width, int height, WindowPlace place)
    : window(std::make_unique<Window>(title, width, height, place)) {}

Application::~Application() = default;

void Application::run(std::unique_ptr<Scene> firstScene) {
    scenes.change(std::move(firstScene));

    Uint64 last = SDL_GetTicksNS();
    while (running) {
        Uint64 now = SDL_GetTicksNS();
        float seconds = (now - last) / 1e9f;
        last = now;

        handleEvents();
        scenes.update(input, std::min(seconds, 0.1f)); // no huge jump after the game was paused, such as while dragging the window
        if (scenes.isQuitting()) break;

        scenes.render(renderer);
        renderer.present(window->width(), window->height());
        window->swap();
    }
}

void Application::handleEvents() {
    input.newFrame({window->width(), window->height()});
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_EVENT_QUIT)
            running = false;
        if (event.type == SDL_EVENT_KEY_DOWN && event.key.scancode == SDL_SCANCODE_F11 && !event.key.repeat)
            window->toggleFullscreen();
        input.handleEvent(event);
    }
}
