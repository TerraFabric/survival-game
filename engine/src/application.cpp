#include "engine/application.h"
#include "platform/window.h"

Application::Application(const char* title, int width, int height)
    : window(std::make_unique<Window>(title, width, height)) {}

Application::~Application() = default;

void Application::run() {
    while (running) {
        handleEvents();
        update();

        renderer.begin();
        render(renderer);
        renderer.end(window->width(), window->height());
        window->swap();
    }
}

void Application::handleEvents() {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_EVENT_QUIT)
            running = false;
    }
}
