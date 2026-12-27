#pragma once
#include <engine/platform/input.h>
#include <entt/entt.hpp>
#include <glm/glm.hpp>

void followPlayer(entt::registry& registry, glm::vec3 position); // where the player is drawn
glm::vec3 wayOnScreen(const entt::registry& registry, glm::vec2 way); // from right and down on the screen to the world
void zoomCamera(entt::registry& registry, int steps, float seconds); // the steps are turns of the mouse wheel

// Turns the camera around the player while its key is held and the mouse moves. A click without moving turns it back.
class CameraTurn {
public:
    void update(entt::registry& registry, const Input& input, bool overUi, float seconds);

private:
    bool holding = false;
    float moved = 0; // window pixels, since the key went down
    float lastMouse = 0;
};
