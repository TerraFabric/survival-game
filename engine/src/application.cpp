#include "engine/application.h"
#include "platform/window.h"
#include <algorithm>

Application::Application(const char* title, int width, int height)
    : window(std::make_unique<Window>(title, width, height)) {}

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

        renderer.begin();
        scenes.render(renderer);
        renderer.end(window->width(), window->height());
        window->swap();
    }
}

void Application::handleEvents() {
    input.newFrame();
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_EVENT_QUIT)
            running = false;
        input.handleEvent(event);
    }
}
