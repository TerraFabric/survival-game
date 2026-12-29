#include "combat.h"
#include "accidents.h"
#include "saved_player.h"
#include "zombies.h"
#include "shared/clothes.h"
#include "shared/combat.h"
#include "shared/skills.h"
#include "shared/tool_care.h"
#include <algorithm>
#include <engine/physics/collider.h>
#include <engine/physics/near.h>
#include <engine/scene/components.h>

bool isSomethingBetween(const entt::registry& registry, glm::vec3 feet, glm::vec3 otherFeet) {
    const float step = 0.15f, low = 1.0f, high = 1.4f; // units. Only what is between these heights is in the way
    const float length = glm::distance(feet, otherFeet);
    for (entt::entity entity : thingsNear(registry, glm::mix(feet, otherFeet, 0.5f), length / 2)) {
        const Transform& transform = registry.get<Transform>(entity);
        const Collider& collider = registry.get<Collider>(entity);
        if (!collider.solid) continue;
        const float size = collider.halfSize.x + collider.halfSize.y + collider.radius;
        const float along = length > 0 ? glm::clamp(glm::dot(transform.position - feet, otherFeet - feet) / (length * length), 0.0f, 1.0f) : 0;
        const glm::vec3 closest = glm::mix(feet, otherFeet, along) - transform.position;
        if (glm::length(glm::vec2(closest.x, closest.z)) > size) continue;
        for (float far = 0; far <= length; far += step)
            if (touches(registry, glm::mix(feet, otherFeet, far / glm::max(length, step)), 0.02f, entity, low, high)) return true;
    }
    return false;
}

// The blood of a zombie ends up on one of the things he wears.
static bool splash(entt::registry& registry, entt::entity player) {
    std::vector<entt::entity> clothes;
    for (entt::entity worn : registry.get<Carrier>(player).containers)
        if (registry.all_of<Clothing>(worn)) clothes.push_back(worn);
    if (clothes.empty()) return false;
    return addBlood(registry, clothes[size_t(randomBetween(0, float(clothes.size()))) % clothes.size()], 0.1f);
}

static entt::entity zombieInFront(const entt::registry& registry, entt::entity player, float reach) {
    const float side = glm::cos(glm::radians(50.0f)); // how far to each side he still hits
    const Transform& own = registry.get<Transform>(player);
    const glm::vec3 front(glm::sin(own.angles.y), 0, glm::cos(own.angles.y));
    entt::entity found = entt::null;
    for (auto [entity, zombie, transform] : registry.view<const Zombie, const Transform>(entt::exclude<Corpse>).each()) {
        const glm::vec3 way = transform.position - own.position;
        const float far = glm::length(glm::vec2(way.x, way.z));
        if (far > reach || glm::abs(way.y) > 1 || glm::dot(way, front) < side * far) continue;
        if (isSomethingBetween(registry, own.position, transform.position)) continue;
        found = entity;
        reach = far; // now only a closer one
    }
    return found;
}

Outcome landAttack(entt::registry& registry, entt::entity player) {
    Outcome outcome{.worldChanged = false};
    const entt::entity item = weaponInHands(registry, player);
    const Weapon& weapon = weaponOf(registry, player); // he can have put it away since he began
    const entt::entity zombie = zombieInFront(registry, player, weapon.reach);
    if (zombie == entt::null) return outcome;

    float damage = weapon.damage;
    if (weapon.skill) damage *= withSkill(registry, player, *weapon.skill, 1.5f);
    if (item != entt::null) damage *= glm::mix(0.5f, 1.0f, sharpnessOf(registry, item)); // half of it when it is blunt
    damage = std::min(damage, registry.get<Zombie>(zombie).health);
    if (weapon.skill) outcome.learned.push_back({*weapon.skill, 0.3f * damage}); // 30 for a whole zombie
    outcome.worldChanged = hurtZombie(registry, zombie, player, damage, weapon.push);
    if (item != entt::null) outcome.worldChanged |= splash(registry, player); // not by shoving
    if (item != entt::null && registry.all_of<Durability>(item) && happens(wearRisk(registry, player))) {
        outcome.says = wearOut(registry, player, item);
        outcome.worldChanged = true;
    }
    return outcome;
}
