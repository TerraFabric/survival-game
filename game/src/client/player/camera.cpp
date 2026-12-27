#include "camera.h"
#include "client/settings/settings.h"
#include <algorithm>
#include <engine/scene/components.h>
#include <glm/gtc/constants.hpp>

void followPlayer(entt::registry& registry, glm::vec3 position) {
    for (auto [entity, transform, camera] : registry.view<Transform, Camera>().each())
        transform.position = position * glm::vec3(1, 0, 1); // it stays level when he jumps
}

glm::vec3 wayOnScreen(const entt::registry& registry, glm::vec2 way) {
    for (auto [entity, camera] : registry.view<const Camera>().each()) return camera.right() * way.x + camera.down() * way.y;
    return {way.x, 0, way.y};
}

void CameraTurn::update(entt::registry& registry, const Input& input, bool overUi, float seconds) {
    const float turnsPerWindow = 0.75f; // from the left side of the window to the right side
    const Key key = keyOf(Action::TurnCamera);
    const float steps = input.mouse().x - lastMouse;
    lastMouse = input.mouse().x;
    if (input.wasPressed(key) && !overUi) {
        holding = true;
        moved = 0;
    }
    const bool letGo = holding && !input.isDown(key);
    if (letGo) holding = false;
    if (holding) moved += glm::abs(steps);

    const float whole = glm::two_pi<float>();
    for (auto [entity, camera] : registry.view<Camera>().each()) {
        // What is in front of the player moves along with the mouse.
        if (holding) camera.yawTarget -= steps / float(std::max(input.windowSize().x, 1)) * turnsPerWindow * whole;
        if (letGo && moved < 5) camera.yawTarget = glm::round(camera.yawTarget / whole) * whole; // the short way back

        float left = camera.yawTarget - camera.yaw;
        camera.yaw += left * (1 - glm::exp(-20 * seconds)); // smooth, like the zoom
        if (glm::abs(left) > 0.0005f) continue;
        camera.yawTarget -= glm::round(camera.yawTarget / whole) * whole; // a whole turn is the same as none
        camera.yaw = camera.yawTarget;
    }
}

void zoomCamera(entt::registry& registry, int steps, float seconds) {
    const int furthest = -2, closest = 3;
    for (auto [entity, camera] : registry.view<Camera>().each()) {
        camera.zoomTarget = std::clamp(camera.zoomTarget + steps, furthest, closest);

        // Go a part of the way that is left, so it starts fast and slows down at the end.
        float left = camera.zoomTarget - camera.zoom;
        camera.zoom += left * (1 - glm::exp(-15 * seconds)); // the same on slow and fast computers
        if (glm::abs(left) < 0.002f) camera.zoom = float(camera.zoomTarget); // or it would never quite arrive
    }
}
