#include "vault.h"
#include "commands.h"
#include "components.h"
#include "movement.h"
#include <engine/physics/collider.h>
#include <engine/scene/components.h>

void startVault(entt::registry& registry) {
    const float reach = 0.4f; // units between the player and the obstacle
    for (auto [entity, transform, collider, controls] : registry.view<Transform, Collider, Controls>(entt::exclude<Vault>).each()) {
        if (!controls.vault) continue;
        for (auto [obstacle, place, box] : registry.view<Transform, Collider, Vaultable>().each()) {
            // Two directions on the ground: along the obstacle, and straight across it.
            float angle = place.angles.y;
            glm::vec3 along(glm::cos(angle), 0, -glm::sin(angle));
            glm::vec3 across(glm::sin(angle), 0, glm::cos(angle));

            glm::vec3 offset = transform.position - place.position;
            if (glm::abs(glm::dot(offset, along)) > box.halfSize.x) continue; // next to its end
            float distance = glm::dot(offset, across); // negative when we are behind it
            if (distance > 0) across = -across;        // now it points from us to the other side
            distance = glm::abs(distance);

            float touching = box.halfSize.y + collider.radius;
            if (distance > touching + reach) continue;
            glm::vec3 facing(glm::sin(transform.angles.y), 0, glm::cos(transform.angles.y));
            if (glm::dot(facing, across) < 0.5f) continue; // more than 60 degrees away from it

            // Land as far behind it as we are in front of it now, if there is room.
            glm::vec3 to = transform.position + across * (distance + glm::max(distance, touching + 0.1f));
            if (!isFree(registry, entity, to) || clampToMap(to) != to) continue;

            registry.emplace<Vault>(entity, transform.position, to);
            collider.moves = false; // or collide() would push him back out of the fence
            transform.angles.y = glm::atan(across.x, across.z);
            break;
        }
    }
}

void vault(entt::registry& registry, float seconds) {
    // As long as the two clips that the client plays. He is only off the ground in the middle, so that is when he moves.
    const float end = 0.66f;
    const float leaves = 0.16f, lands = 0.50f;

    for (auto [entity, transform, collider, vault] : registry.view<Transform, Collider, Vault>().each()) {
        vault.time += seconds;

        float amount = glm::clamp((vault.time - leaves) / (lands - leaves), 0.0f, 1.0f);
        transform.position = glm::mix(vault.from, vault.to, amount);
        transform.position.y = 0.25f * 4 * amount * (1 - amount); // the clip lifts him too, this is a bit extra

        if (vault.time >= end) {
            collider.moves = true;
            registry.remove<Vault>(entity); // last, because it deletes vault. Now movePlayers takes over again
        }
    }
}
