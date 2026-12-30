#include "player/Player.h"

#include "vox/physics/Collision.h"
#include "GameConfig.h"

static constexpr float walkSpeed = 4; // units per second
static constexpr float playerRadius = 0.5f;
static constexpr float playerHeight = 2.0f;

glm::vec3 MovePlayer(vox::Scene& scene, glm::vec3 position, glm::vec2 direction)
{
    // Someone who cheats could send a long one, to be faster than the others.
    const float length = glm::length(direction);
    if (length > 1) direction /= length;

    position += glm::vec3(direction.x, 0, direction.y) * walkSpeed * tickSeconds;
    return vox::ResolveCollision(scene, position, playerRadius, playerHeight);
}
