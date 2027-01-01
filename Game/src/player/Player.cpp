#include "player/Player.h"

#include "vox/physics/Collision.h"
#include "GameConfig.h"

static constexpr float walkSpeed = 4; // units per second

vox::Entity FindPlayer(vox::Scene& scene, vox::ClientId id)
{
    for (auto [entity, player] : scene.Each<Player>())
        if (player.id == id) return entity;
    return {};
}

glm::vec3 MovePlayer(vox::Scene& scene, glm::vec3 position, glm::vec2 direction, float speed)
{
    // Someone who cheats could send a long one, to be faster than the others.
    const float length = glm::length(direction);
    if (length > 1) direction /= length;

    position += glm::vec3(direction.x, 0, direction.y) * walkSpeed * speed * tickSeconds;
    return vox::ResolveCollision(scene, position, playerRadius, playerHeight);
}
