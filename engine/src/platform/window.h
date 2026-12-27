#pragma once
#include "engine/platform/window_place.h"
#include <SDL3/SDL.h>

// A window with an OpenGL 4.5 context.
class Window {
public:
    Window(const char* title, int width, int height, WindowPlace place);
    ~Window();
    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    void swap(); // show the finished frame
    void setFullscreen(bool on);
    void setVsync(bool on);
    int width() const;  // in pixels
    int height() const;

private:
    SDL_Window* window = nullptr;
    SDL_GLContext context = nullptr;
};
