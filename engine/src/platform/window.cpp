#include "window.h"
#include <glad/glad.h>
#include <stdexcept>
#include <string>

static void check(bool ok) {
    if (!ok) throw std::runtime_error(std::string("Could not open the window: ") + SDL_GetError());
}

Window::Window(const char* title, int width, int height) {
    check(SDL_Init(SDL_INIT_VIDEO));

    // The OpenGL version has to be chosen before the window is created.
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 5);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);

    // Fullscreen here is a window without borders, at the resolution the monitor already has.
    // The width and height are for after leaving fullscreen.
    window = SDL_CreateWindow(title, width, height, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_FULLSCREEN);
    check(window);
    context = SDL_GL_CreateContext(window);
    check(context);
    SDL_GL_SetSwapInterval(1); // vsync

    // Find the OpenGL functions in the graphics driver.
    if (!gladLoadGLLoader((GLADloadproc)SDL_GL_GetProcAddress))
        throw std::runtime_error("Could not load OpenGL");
}

Window::~Window() {
    SDL_GL_DestroyContext(context);
    SDL_DestroyWindow(window);
    SDL_Quit();
}

void Window::swap() { SDL_GL_SwapWindow(window); }

void Window::toggleFullscreen() {
    bool fullscreen = SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN;
    SDL_SetWindowFullscreen(window, !fullscreen);
}

int Window::width() const {
    int width = 0;
    SDL_GetWindowSizeInPixels(window, &width, nullptr);
    return width;
}

int Window::height() const {
    int height = 0;
    SDL_GetWindowSizeInPixels(window, nullptr, &height);
    return height;
}
