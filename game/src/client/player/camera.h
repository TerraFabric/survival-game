#pragma once
#include <engine/platform/input.h>
#include <entt/entt.hpp>
#include <glm/glm.hpp>

void followPlayer(entt::registry& registry, glm::vec3 position); // keeps the middle of his body in the middle of the screen
glm::vec3 wayOnScreen(const entt::registry& registry, glm::vec2 way); // from right and down on the screen to the world
void zoomCamera(entt::registry& registry, int steps, float seconds); // the steps are turns of the mouse wheel

// While its key is held, moving the mouse to the side turns the camera around the player, and up or down tilts it.
// A click without moving puts it back.
class CameraTurn {
public:
    void update(entt::registry& registry, const Input& input, bool overUi, float seconds);

private:
    bool holding = false;
    float moved = 0; // window pixels, since the key went down
    glm::vec2 lastMouse{0};
};
