#include "application.h"
#include <glad/glad.h>

Application::Application(const char* title, int width, int height)
    : window(title, width, height) {}

void Application::run() {
    while (running) {
        handleEvents();
        update();

        glClearColor(0.10f, 0.16f, 0.24f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        render();
        window.swap();
    }
}

void Application::handleEvents() {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_EVENT_QUIT)
            running = false;
        if (event.type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED)
            glViewport(0, 0, event.window.data1, event.window.data2);
    }
}
