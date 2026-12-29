#include "vault.h"
#include "components.h"
#include "movement.h"
#include <engine/physics/collider.h>
#include <engine/scene/components.h>

void startVault(entt::registry& registry, entt::entity player) {
    if (registry.all_of<Vault>(player)) return; // already jumping
    const float reach = 0.4f; // units between the player and the obstacle
    Transform& transform = registry.get<Transform>(player);
    float radius = registry.get<Collider>(player).radius;
    for (auto [obstacle, place, box] : registry.view<Transform, Collider, Vaultable>().each()) {
        // Two directions on the ground: along the obstacle, and straight across it.
        float angle = place.angles.y;
        glm::vec3 along(glm::cos(angle), 0, -glm::sin(angle));
        glm::vec3 across(glm::sin(angle), 0, glm::cos(angle));

        glm::vec3 offset = transform.position - place.position;
        if (glm::abs(offset.y) > 1) continue; // on another floor
        if (glm::abs(glm::dot(offset, along)) > box.halfSize.x) continue; // next to its end
        float distance = glm::dot(offset, across); // negative when we are behind it
        if (distance > 0) across = -across;        // now it points from us to the other side
        distance = glm::abs(distance);

        float touching = box.halfSize.y + radius;
        if (distance > touching + reach) continue;
        glm::vec3 facing(glm::sin(transform.angles.y), 0, glm::cos(transform.angles.y));
        if (glm::dot(facing, across) < 0.5f) continue; // more than 60 degrees away from it

        // Something can be above it, such as the wall around a window. Then only its middle is open.
        const float over = 1.15f, head = 1.7f; // above the ground. He makes himself small
        const float side = glm::dot(offset, along);
        glm::vec3 slide(0);
        if (!isFree(registry, player, transform.position + across * distance, over, head)) {
            if (glm::abs(side) > 0.7f || !isFree(registry, player, place.position, over, head)) continue;
            slide = -side * along;
        }
        // Land as far behind it as we are in front of it now, if there is room.
        glm::vec3 to = transform.position + slide + across * (distance + glm::max(distance, touching + 0.1f));
        if (!isFree(registry, player, to) || clampToMap(to) != to) continue;

        const bool low = !isFree(registry, player, transform.position + slide + across * distance, over, 2.6f);
        registry.emplace<Vault>(player, transform.position, to, 0.0f, low);
        transform.angles.y = glm::atan(across.x, across.z);
        break;
    }
}

float secondsOf(const Vault& vault) { return vault.low ? 1.10f : 0.73f; }

glm::vec3 placeIn(const Vault& vault) {
    // In seconds: when he starts to move, and when he is on the other side. The clips Vault and Vault_Window in
    // make_survivor.py are made for exactly this and secondsOf, or his hands and feet would slide.
    const float leaves = vault.low ? 0.12f : 0.04f, lands = vault.low ? 0.90f : 0.62f;
    float amount = glm::clamp((vault.time - leaves) / (lands - leaves), 0.0f, 1.0f);
    amount = glm::mix(amount, glm::smoothstep(0.0f, 1.0f, amount), 0.5f); // a bit slower at the start and the end
    glm::vec3 position = glm::mix(vault.from, vault.to, amount);
    position.y += 0.25f * 4 * amount * (1 - amount); // the clip lifts him too, this is a bit extra
    return position;
}

void vault(entt::registry& registry, entt::entity player, float seconds) {
    Vault* vault = registry.try_get<Vault>(player);
    if (!vault) return;
    vault->time += seconds;
    registry.get<Transform>(player).position = placeIn(*vault);
    if (vault->time >= secondsOf(*vault)) registry.remove<Vault>(player);
}
