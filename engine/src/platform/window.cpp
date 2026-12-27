#include "window.h"
#include <glad/glad.h>
#include <stdexcept>
#include <string>

static void check(bool ok) {
    if (!ok) throw std::runtime_error(std::string("Could not open the window: ") + SDL_GetError());
}

Window::Window(const char* title, int width, int height, WindowPlace place) {
    check(SDL_Init(SDL_INIT_VIDEO));

    // The OpenGL version has to be chosen before the window is created.
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 5);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);

    // Fullscreen here is a window without borders, at the resolution the monitor already has.
    // The width and height are for after leaving fullscreen.
    SDL_WindowFlags flags = SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE;
    if (place == WindowPlace::Fullscreen) flags |= SDL_WINDOW_FULLSCREEN;
    window = SDL_CreateWindow(title, width, height, flags);
    check(window);
    if (SDL_Rect free; place != WindowPlace::Fullscreen && SDL_GetDisplayUsableBounds(SDL_GetDisplayForWindow(window), &free)) {
        const int border = 8, bar = 40; // about the size of what Windows puts around it
        SDL_SetWindowSize(window, free.w / 2 - 2 * border, free.h - bar - border);
        SDL_SetWindowPosition(window, free.x + border + (place == WindowPlace::Right ? free.w / 2 : 0), free.y + bar);
    }
    context = SDL_GL_CreateContext(window);
    check(context);
    SDL_GL_SetSwapInterval(1); // vsync
    SDL_StartTextInput(window); // so typing also arrives as text, see Input::typed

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
