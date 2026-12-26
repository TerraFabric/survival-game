#include "engine/platform/window.h"
#include <SDL3/SDL.h>
#include <stdexcept>

namespace engine {
namespace {
[[noreturn]] void fail(const char* what) {
    throw std::runtime_error(std::string(what) + ": " + SDL_GetError());
}
} // namespace

Window::Window(const std::string& title, int width, int height) {
    if (!SDL_Init(SDL_INIT_VIDEO)) fail("SDL_Init");

    // These describe the context we want, so they must be set before the window exists.
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 5);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
#ifndef NDEBUG
    // Slower, but the driver then explains every mistake. gfx::Device prints the messages.
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_DEBUG_FLAG);
#endif
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    // The window only receives the finished picture, so it needs no depth buffer.
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 0);

    window_ = SDL_CreateWindow(title.c_str(), width, height,
                               SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
    if (window_) context_ = SDL_GL_CreateContext(window_);
    if (!context_) {
        // The destructor does not run when a constructor throws, so clean up here.
        std::string error = SDL_GetError();
        destroy();
        throw std::runtime_error("cannot open an OpenGL 4.5 window: " + error);
    }
    SDL_GL_SetSwapInterval(1); // vsync; if the driver refuses, we just run without it
    SDL_GetWindowSizeInPixels(window_, &width_, &height_);
}

Window::~Window() { destroy(); }

void Window::destroy() {
    if (context_) SDL_GL_DestroyContext(context_);
    if (window_) SDL_DestroyWindow(window_);
    SDL_Quit();
}

bool Window::pumpEvents() {
    bool open = true;
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        switch (event.type) {
        case SDL_EVENT_QUIT: open = false; break;
        case SDL_EVENT_WINDOW_MINIMIZED: minimized_ = true; break;
        case SDL_EVENT_WINDOW_RESTORED: minimized_ = false; break;
        case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
            width_ = event.window.data1;
            height_ = event.window.data2;
            break;
        }
    }
    return open;
}

void Window::present() { SDL_GL_SwapWindow(window_); }
void Window::setTitle(const std::string& title) { SDL_SetWindowTitle(window_, title.c_str()); }

void* Window::glFunction(const char* name) {
    return reinterpret_cast<void*>(SDL_GL_GetProcAddress(name));
}

} // namespace engine
