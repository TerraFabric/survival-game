#pragma once
#include "engine/graphics.h"
#include "engine/scene/scene.h"
#include <memory>

// Runs one scene at a time.
class SceneManager {
public:
    // The switch happens at the start of the next frame, so a scene can safely
    // ask for it from its own update.
    void change(std::unique_ptr<Scene> scene);

    void quit() { quitting = true; } // closes the game

    Graphics graphics; // a change is used from the next frame on

    // Application calls these.
    bool isQuitting() const { return quitting; }
    void update(const Input& input, float seconds);
    void render(Renderer& renderer);

private:
    std::unique_ptr<Scene> current;
    std::unique_ptr<Scene> next;
    bool quitting = false;
};
