#include "camera.h"
#include "shared/components.h"
#include <algorithm>
#include <engine/scene/components.h>

void followPlayer(entt::registry& registry) {
    for (auto [player, playerTransform, tag] : registry.view<Transform, Player>().each())
        for (auto [camera, cameraTransform, settings] : registry.view<Transform, Camera>().each())
            cameraTransform.position = playerTransform.position * glm::vec3(1, 0, 1); // it stays level when he jumps
}

void zoomCamera(entt::registry& registry, int steps, float seconds) {
    const int furthest = -1, closest = 3;
    for (auto [entity, camera] : registry.view<Camera>().each()) {
        camera.zoomTarget = std::clamp(camera.zoomTarget + steps, furthest, closest);

        // Go a part of the way that is left, so it starts fast and slows down at the end.
        float left = camera.zoomTarget - camera.zoom;
        camera.zoom += left * (1 - glm::exp(-15 * seconds)); // the same on slow and fast computers
        if (glm::abs(left) < 0.002f) camera.zoom = float(camera.zoomTarget); // or it would never quite arrive
    }
}
