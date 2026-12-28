#include "player_camera.h"
#include "client/world/person_look.h"
#include "shared/components.h"
#include <engine/scene/components.h>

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
