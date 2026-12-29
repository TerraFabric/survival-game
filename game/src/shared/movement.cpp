#include "movement.h"
#include "components.h"
#include "grass.h"
#include "items.h"
#include "skills.h"
#include "storeys.h"
#include <algorithm>
#include <engine/scene/components.h>

void stopWalking(entt::registry& registry, entt::entity entity) {
    Player& player = registry.get<Player>(entity);
    player.speed = 0;
    player.running = false;
}

void movePlayer(entt::registry& registry, entt::entity entity, const Command& command) {
    stopWalking(registry, entity);
    Player& player = registry.get<Player>(entity);
    Transform& transform = registry.get<Transform>(entity);
    if (command.look) transform.angles.y = command.angle;
    glm::vec3 direction(command.walk.x, 0, command.walk.y);
    if (direction == glm::vec3(0)) return;
    direction = glm::normalize(direction); // or diagonals would be faster

    float load = burden(registry, entity); // 0 to 1
    const float runningLeft = partLeft(registry, entity, Effect::Running); // 0 when he is exhausted
    player.running = command.run && !command.look && load == 0 && runningLeft > 0;
    const float runSpeed = player.runSpeed * withSkill(registry, entity, runningSkill(), 1.25f);
    const float lookSpeed = player.lookSpeed * withSkill(registry, entity, nimbleSkill(), 1.5f);
    player.speed = player.running ? glm::mix(player.walkSpeed, runSpeed, runningLeft) : (command.look ? lookSpeed : player.walkSpeed) * glm::mix(1.0f, 0.5f, load);
    const float slowest = 0.55f; // part of his speed that is left in the highest grass
    player.speed *= glm::mix(1.0f, slowest, grassAt(registry, transform.position)) * partLeft(registry, entity, Effect::Walking);
    transform.position += direction * player.speed * command.seconds;
    if (!command.look) transform.angles.y = glm::atan(direction.x, direction.z); // face the way we walk
}

bool isFalling(const entt::registry& registry, entt::entity player) {
    const glm::vec3 position = registry.get<Transform>(player).position;
    return position.y > groundUnder(registry, position).height + stepHeight;
}

void findFooting(entt::registry& registry, entt::entity player, float seconds) {
    const float fallSpeed = 7; // units per second. Always the same, so there is no speed to remember
    glm::vec3& position = registry.get<Transform>(player).position;
    const float ground = groundUnder(registry, position).height;
    position.y = position.y > ground + stepHeight ? glm::max(ground, position.y - fallSpeed * seconds) : ground;
}

glm::vec3 clampToMap(glm::vec3 position) {
    const float side = 0.5f;
    position.x = std::clamp(position.x, -mapSize / 2 + side, mapSize / 2 - side);
    position.z = std::clamp(position.z, -mapSize / 2 + side, mapSize / 2 - side);
    return position;
}

void keepOnMap(entt::registry& registry, entt::entity player) {
    glm::vec3& position = registry.get<Transform>(player).position;
    position = clampToMap(position);
}
