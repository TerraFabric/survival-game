#pragma once
#include "engine/platform/input.h"
#include "engine/renderer/renderer.h"
#include <memory>

class Window; // private to the engine

// Owns the window and runs the main loop. The game inherits from it.
class Application {
public:
    Application(const char* title, int width, int height);
    virtual ~Application();

    void run();

protected:
    virtual void update(const Input& input, float seconds) = 0; // once per frame, with the time since the last one
    virtual void render(Renderer& renderer) = 0; // called after update, on a cleared screen

private:
    void handleEvents();

    std::unique_ptr<Window> window; // first, because the renderer needs its OpenGL context
    Renderer renderer;
    Input input;
    bool running = true;
};
