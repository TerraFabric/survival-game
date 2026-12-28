#pragma once
#include "engine/graphics.h"
#include "engine/platform/input.h"
#include "engine/platform/window_place.h"
#include "engine/renderer/renderer.h"
#include "engine/scene/scene_manager.h"
#include <memory>

class DebugUi; // these two are private to the engine
class Window;

// Owns the window and runs the main loop.
class Application {
public:
    // F11 switches between fullscreen and a window of this size. The place decides how it starts, not the graphics.
    Application(const char* title, int width, int height, WindowPlace place, Graphics graphics);
    ~Application();

    Ui& ui() { return renderer.ui; } // to give it its art
    void run(std::unique_ptr<Scene> firstScene);

private:
    void handleEvents();
    void applyGraphics(); // what a scene or F11 changed

    // The order matters: the renderer needs the window's OpenGL context, and the
    // scenes must be deleted before both, because their textures live in OpenGL.
    std::unique_ptr<Window> window;
    std::unique_ptr<DebugUi> debugUi;
    Renderer renderer;
    Input input;
    SceneManager scenes;
    Graphics applied; // what the window has now
    bool running = true;
};
