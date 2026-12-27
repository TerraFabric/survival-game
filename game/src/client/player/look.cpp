#include "look.h"
#include "client/world/mouse_ray.h"
#include <engine/renderer/sight.h>
#include <engine/scene/components.h>
#include <glm/gtc/constants.hpp>

std::optional<float> angleToMouse(const entt::registry& registry, entt::entity player, const Input& input) {
    // Where the mouse is at the height of his chest. On the ground, it would be behind him when it is on his head.
    const float chest = 1.0f;
    MouseRay ray = mouseRay(registry, input);
    glm::vec3 way = ray.at(chest / ray.toCamera.y) - registry.get<Transform>(player).position;
    if (glm::length(glm::vec2(way.x, way.z)) < 0.2f) return {};
    return glm::atan(way.x, way.z);
}

void turnSight(entt::registry& registry, entt::entity player, float seconds) {
    float angle = registry.get<Transform>(player).angles.y;
    Sight* sight = registry.try_get<Sight>(player);
    if (!sight) {
        registry.emplace<Sight>(player).angle = angle;
        return;
    }
    // The short way around: from half a turn to the left, to half a turn to the right.
    float left = glm::mod(angle - sight->angle + glm::pi<float>(), glm::two_pi<float>()) - glm::pi<float>();
    sight->angle += left * (1 - glm::exp(-12 * seconds));
}
