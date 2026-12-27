#include "movement.h"
#include "commands.h"
#include "components.h"
#include "items.h"
#include <algorithm>
#include <engine/scene/components.h>

void movePlayers(entt::registry& registry, float seconds) {
    for (auto [entity, transform, player, controls] : registry.view<Transform, Player, Controls>(entt::exclude<Vault>).each()) {
        glm::vec3 direction(controls.walk.x, 0, controls.walk.y);
        player.speed = 0;
        player.running = false;
        if (direction == glm::vec3(0)) continue;
        direction = glm::normalize(direction); // or diagonals would be faster

        float load = burden(registry, entity); // 0 to 1
        player.running = controls.run && load == 0;
        player.speed = player.running ? player.runSpeed : player.walkSpeed * glm::mix(1.0f, 0.5f, load);
        transform.position += direction * player.speed * seconds;
        transform.angles.y = glm::atan(direction.x, direction.z); // face the way we walk
    }
}

glm::vec3 clampToMap(glm::vec3 position) {
    const float side = 0.5f;
    const float back = 3.5f; // more here, because his head is higher on the screen than his feet
    position.x = std::clamp(position.x, -mapSize / 2 + side, mapSize / 2 - side);
    position.z = std::clamp(position.z, -mapSize / 2 + back, mapSize / 2 - side);
    return position;
}

// The camera stops at the edge of the map, so the players have to stop too, or they walk out of the picture.
void keepPlayersOnMap(entt::registry& registry) {
    for (auto [entity, transform, player] : registry.view<Transform, Player>().each())
        transform.position = clampToMap(transform.position);
}
