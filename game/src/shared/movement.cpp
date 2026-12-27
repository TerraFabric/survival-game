#include "movement.h"
#include "components.h"
#include "items.h"
#include <algorithm>
#include <engine/scene/components.h>

void movePlayer(entt::registry& registry, entt::entity entity, const Command& command) {
    Player& player = registry.get<Player>(entity);
    player.speed = 0;
    player.running = false;
    glm::vec3 direction(command.walk.x, 0, command.walk.y);
    if (direction == glm::vec3(0)) return;
    direction = glm::normalize(direction); // or diagonals would be faster

    float load = burden(registry, entity); // 0 to 1
    player.running = command.run && load == 0;
    player.speed = player.running ? player.runSpeed : player.walkSpeed * glm::mix(1.0f, 0.5f, load);
    Transform& transform = registry.get<Transform>(entity);
    transform.position += direction * player.speed * command.seconds;
    transform.angles.y = glm::atan(direction.x, direction.z); // face the way we walk
}

glm::vec3 clampToMap(glm::vec3 position) {
    const float side = 0.5f;
    const float back = 3.5f; // more here, because his head is higher on the screen than his feet
    position.x = std::clamp(position.x, -mapSize / 2 + side, mapSize / 2 - side);
    position.z = std::clamp(position.z, -mapSize / 2 + back, mapSize / 2 - side);
    return position;
}

// The camera stops at the edge of the map, so the players have to stop too, or they walk out of the picture.
void keepOnMap(entt::registry& registry, entt::entity player) {
    glm::vec3& position = registry.get<Transform>(player).position;
    position = clampToMap(position);
}
