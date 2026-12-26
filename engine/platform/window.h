// The window, its OpenGL context, and the messages Windows sends to it.
// window.cpp is the only file that uses SDL.
#pragma once
#include <string>

struct SDL_Window;
struct SDL_GLContextState;

namespace engine {

class Window {
public:
    Window(const std::string& title, int width, int height); // throws std::runtime_error
    ~Window();
    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    bool pumpEvents();  // call once per frame; false once the user closes the window
    void present();     // show the finished frame, waiting for the monitor (vsync)
    void setTitle(const std::string& title);

    // Size in real pixels, which is what OpenGL wants. Zero-sized means nothing to draw.
    int width() const { return width_; }
    int height() const { return height_; }
    bool minimized() const { return minimized_; }

    // Finds an OpenGL function in the driver by name. Passed to gfx::Device.
    static void* glFunction(const char* name);

private:
    void destroy();

    SDL_Window* window_ = nullptr;
    SDL_GLContextState* context_ = nullptr;
    int width_ = 0, height_ = 0;
    bool minimized_ = false;
};

} // namespace engine
