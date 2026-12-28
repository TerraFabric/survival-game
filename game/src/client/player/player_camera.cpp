#include "player_camera.h"
#include "client/settings/settings.h"
#include "client/world/person_look.h"
#include "shared/components.h"
#include <algorithm>
#include <engine/scene/components.h>
#include <glm/gtc/constants.hpp>

glm::vec3 wayOnScreen(const entt::registry& registry, glm::vec2 way) {
    for (auto [entity, camera] : registry.view<const Camera>().each()) return camera.right() * way.x + camera.down() * way.y;
    return {way.x, 0, way.y};
}

void PlayerCamera::lateUpdate(float seconds) {
    zoom(seconds);
    turn(seconds);
    follow(seconds); // last, because it depends on the tilt
    showChoice();
}

void PlayerCamera::showChoice() {
    const TryOn* tried = registry().try_get<TryOn>(player);
    if (!tried && !choosing) return;
    choosing = tried;
    Camera& camera = get<Camera>();
    camera.pixelsPerUnit = tried ? 40 : Camera().pixelsPerUnit;
    camera.pitchTarget = tried ? glm::radians(20.0f) : Camera().pitch;
    if (!tried) return;
    const float wide = float(input().windowSize().x) / camera.scale(input().windowSize()) / camera.pixelsPerUnit; // units on the screen
    get<Transform>().position += camera.right() * (0.5f - tried->at) * wide;
}

void PlayerCamera::follow(float seconds) {
    const float middle = 0.9f; // units above his feet
    const Camera& camera = get<Camera>();
    // The camera looks at the floor he is on, so take the place on the ground that we see behind the middle of his body.
    const glm::vec3 behind = -camera.down() * middle * glm::cos(camera.pitch) / glm::sin(camera.pitch);
    const glm::vec3 feet = registry().get<Transform>(player).position;
    if (glm::abs(feet.y - height) > 5) height = feet.y; // the first time, or he is somewhere else
    if (!registry().all_of<Vault>(player)) height += (feet.y - height) * (1 - glm::exp(-12 * seconds)); // it stays level when he jumps
    const float pixel = 1 / (camera.pixelsPerUnit * glm::cos(camera.pitch)); // of the picture, for something upright
    const float level = glm::round(height / pixel) * pixel; // or the ground would flicker
    get<Transform>().position = glm::vec3(feet.x, level, feet.z) + behind;
}

void PlayerCamera::zoom(float seconds) {
    const int furthest = -2, closest = 3;
    Camera& camera = get<Camera>();
    if (!mouse.overWindow) camera.zoomTarget = std::clamp(camera.zoomTarget + input().wheel(), furthest, closest); // over a list, the wheel scrolls it

    // Go a part of the way that is left, so it starts fast and slows down at the end.
    float left = camera.zoomTarget - camera.zoom;
    camera.zoom += left * (1 - glm::exp(-15 * seconds)); // the same on slow and fast computers
    if (glm::abs(left) < 0.002f) camera.zoom = float(camera.zoomTarget); // or it would never quite arrive
}

// While its key is held, moving the mouse to the side turns the camera around the player, and up or down tilts it.
// A click without moving puts it back.
void PlayerCamera::turn(float seconds) {
    const float turnsPerWindow = 0.75f; // from the left side of the window to the right side
    const float tiltPerWindow = glm::radians(100.0f); // from the top to the bottom
    const float flattest = glm::radians(25.0f), steepest = glm::radians(75.0f);
    const Key key = keyOf(Action::TurnCamera);
    const glm::vec2 steps = input().mouse() - lastMouse;
    lastMouse = input().mouse();
    if (input().wasPressed(key) && !mouse.overInterface) {
        holding = true;
        moved = 0;
    }
    const bool letGo = holding && !input().isDown(key);
    if (letGo) holding = false;
    if (holding) moved += glm::abs(steps.x) + glm::abs(steps.y);

    const float whole = glm::two_pi<float>();
    Camera& camera = get<Camera>();
    if (holding) { // what is in front of the player moves along with the mouse
        const glm::vec2 part = steps / glm::vec2(glm::max(input().windowSize(), 1));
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
    if (glm::abs(left) > 0.0005f) return;
    camera.yawTarget -= glm::round(camera.yawTarget / whole) * whole; // a whole turn is the same as none
    camera.yaw = camera.yawTarget;
}
