#pragma once
#include "engine/platform/input.h"
#include "engine/platform/window_place.h"
#include "engine/renderer/renderer.h"
#include "engine/scene/scene_manager.h"
#include <memory>

class Window; // private to the engine

// Owns the window and runs the main loop.
class Application {
public:
    // F11 switches between fullscreen and a window of this size.
    Application(const char* title, int width, int height, WindowPlace place = WindowPlace::Fullscreen);
    ~Application();

    Ui& ui() { return renderer.ui; } // to give it its art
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
