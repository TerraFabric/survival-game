#pragma once
#include "engine/scene/scene.h"
#include <memory>

// Runs one scene at a time.
class SceneManager {
public:
    // The switch happens at the start of the next frame, so a scene can safely
    // ask for it from its own update.
    void change(std::unique_ptr<Scene> scene);

    // Application calls these.
    void update(const Input& input, float seconds);
    void render(Renderer& renderer);

private:
    std::unique_ptr<Scene> current;
    std::unique_ptr<Scene> next;
};
