#pragma once
#include "engine/platform/input.h"
#include "engine/renderer/renderer.h"
#include "engine/scene/scene_manager.h"
#include <memory>

class Window; // private to the engine

// Owns the window and runs the main loop.
class Application {
public:
    // Starts in fullscreen, and F11 switches to a window of this size and back.
    Application(const char* title, int width, int height);
    ~Application();

    void run(std::unique_ptr<Scene> firstScene);

private:
    void handleEvents();

    // The order matters: the renderer needs the window's OpenGL context, and the
    // scenes must be deleted before both, because their textures live in OpenGL.
    std::unique_ptr<Window> window;
    Renderer renderer;
    Input input;
    SceneManager scenes;
    bool running = true;
};
