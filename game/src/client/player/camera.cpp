#include "camera.h"
#include "client/settings/settings.h"
#include <algorithm>
#include <engine/scene/components.h>
#include <glm/gtc/constants.hpp>

void followPlayer(entt::registry& registry, glm::vec3 position) {
    const float middle = 0.9f; // units above his feet
    for (auto [entity, transform, camera] : registry.view<Transform, Camera>().each()) {
        // The camera looks at the ground, so take the place on the ground that we see behind the middle of his body.
        const glm::vec3 behind = -camera.down() * middle * glm::cos(camera.pitch) / glm::sin(camera.pitch);
        transform.position = position * glm::vec3(1, 0, 1) + behind; // it stays level when he jumps
    }
}

glm::vec3 wayOnScreen(const entt::registry& registry, glm::vec2 way) {
    for (auto [entity, camera] : registry.view<const Camera>().each()) return camera.right() * way.x + camera.down() * way.y;
    return {way.x, 0, way.y};
}

void CameraTurn::update(entt::registry& registry, const Input& input, bool overUi, float seconds) {
    const float turnsPerWindow = 0.75f; // from the left side of the window to the right side
    const float tiltPerWindow = glm::radians(100.0f); // from the top to the bottom
    const float flattest = glm::radians(25.0f), steepest = glm::radians(75.0f);
    const Key key = keyOf(Action::TurnCamera);
    const glm::vec2 steps = input.mouse() - lastMouse;
    lastMouse = input.mouse();
    if (input.wasPressed(key) && !overUi) {
        holding = true;
        moved = 0;
    }
    const bool letGo = holding && !input.isDown(key);
    if (letGo) holding = false;
    if (holding) moved += glm::abs(steps.x) + glm::abs(steps.y);

    const float whole = glm::two_pi<float>();
    for (auto [entity, camera] : registry.view<Camera>().each()) {
        // What is in front of the player moves along with the mouse.
        if (holding) {
            const glm::vec2 part = steps / glm::vec2(glm::max(input.windowSize(), 1));
            camera.yawTarget -= part.x * turnsPerWindow * whole;
            camera.pitchTarget = glm::clamp(camera.pitchTarget + part.y * tiltPerWindow, flattest, steepest);
        }
        if (letGo && moved < 5) {
            camera.yawTarget = glm::round(camera.yawTarget / whole) * whole; // the short way back
            camera.pitchTarget = Camera().pitch;
        }

        float tilt = camera.pitchTarget - camera.pitch;
        camera.pitch = glm::abs(tilt) > 0.0005f ? camera.pitch + tilt * (1 - glm::exp(-20 * seconds)) : camera.pitchTarget;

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
