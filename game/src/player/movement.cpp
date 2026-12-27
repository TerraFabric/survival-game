#include "movement.h"
#include "components.h"
#include "inventory/items.h"
#include <algorithm>
#include <engine/animation/animator.h>
#include <engine/platform/input.h>
#include <engine/scene/components.h>

void movePlayer(entt::registry& registry, const Input& input, float seconds) {
    glm::vec3 direction(input.isDown(Key::D) - input.isDown(Key::A), 0,
                        input.isDown(Key::S) - input.isDown(Key::W));
    bool moving = direction != glm::vec3(0);
    if (moving) direction = glm::normalize(direction); // or diagonals would be faster

    for (auto [entity, transform, animator, player] : registry.view<Transform, Animator, Player>(entt::exclude<Vault>).each()) {
        if (moving) {
            float load = burden(registry, entity); // 0 to 1
            bool running = input.isDown(Key::Shift) && load == 0;
            float speed = running ? player.runSpeed : player.walkSpeed * glm::mix(1.0f, 0.5f, load);
            transform.position += direction * speed * seconds;
            transform.angles.y = glm::atan(direction.x, direction.z); // face the way we walk
            // Match the clip to the speed, so the feet slide less over the ground.
            if (running) animator.play("Run", speed / player.runClipSpeed);
            else animator.play("Walk", speed / player.walkClipSpeed);
        } else {
            animator.play("Idle");
        }
    }
}

glm::vec3 clampToMap(glm::vec3 position, float mapSize) {
    const float side = 0.5f;
    const float back = 3.5f; // more here, because his head is higher on the screen than his feet
    position.x = std::clamp(position.x, -mapSize / 2 + side, mapSize / 2 - side);
    position.z = std::clamp(position.z, -mapSize / 2 + back, mapSize / 2 - side);
    return position;
}

// The camera stops at the edge of the map, so the player has to stop too, or he walks out of the picture.
void keepPlayerOnMap(entt::registry& registry, float mapSize) {
    for (auto [entity, transform, player] : registry.view<Transform, Player>().each())
        transform.position = clampToMap(transform.position, mapSize);
}
