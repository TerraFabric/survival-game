#include "combat.h"
#include "accidents.h"
#include "saved_player.h"
#include "zombies.h"
#include "shared/building.h"
#include "shared/clothes.h"
#include "shared/combat.h"
#include "shared/skills.h"
#include "shared/tool_care.h"
#include <algorithm>
#include <engine/physics/collider.h>
#include <engine/physics/near.h>
#include <engine/scene/components.h>

static bool isAtGlass(glm::vec3 feet, const Transform& wall, const Collider& collider) {
    return glm::abs(feet.y - wall.position.y) < 1 && distanceTo(feet, wall, collider) <= 0;
}

bool isSomethingBetween(const entt::registry& registry, glm::vec3 feet, glm::vec3 otherFeet, bool seesThroughGlass) {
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
        const Glass* glass = registry.try_get<Glass>(entity);
        const bool isPane = glass && glass->isInTheWay() && !seesThroughGlass; // then all of it is in the way
        for (float far = 0; far <= length; far += step) {
            const glm::vec3 place = glm::mix(feet, otherFeet, far / glm::max(length, step));
            if (touches(registry, place, 0.02f, entity, low, high) || (isPane && isAtGlass(place, transform, collider))) return true;
        }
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

// Whole glass that he can reach, straight ahead.
static entt::entity glassInFront(const entt::registry& registry, entt::entity player, float reach) {
    const float step = 0.1f; // units
    const Transform& own = registry.get<Transform>(player);
    const glm::vec3 front(glm::sin(own.angles.y), 0, glm::cos(own.angles.y));
    for (float far = 0; far <= reach; far += step)
        for (entt::entity entity : thingsNear(registry, own.position + far * front, 0))
            if (const Glass* glass = registry.try_get<Glass>(entity); glass && glass->isInTheWay() && isAtGlass(own.position + far * front, registry.get<Transform>(entity), registry.get<Collider>(entity))) return entity;
    return entt::null;
}

void breakGlass(entt::registry& registry, entt::entity player, entt::entity window, bool withBody) {
    registry.get<Glass>(window).broken = true;
    if (withBody) riskAccident(registry, player, typeOf(registry.get<Building>(window).id).glassAccidents);
}

bool jumpThroughGlass(entt::registry& registry, entt::entity player, const Vault& jump) {
    const entt::entity wall = jumpedOver(registry, jump), over = wall == entt::null ? wall : thingInOpening(registry, wall);
    const Glass* glass = over == entt::null ? nullptr : registry.try_get<Glass>(over);
    if (!glass || glass->open) return false;
    if (glass->broken) {
        riskAccident(registry, player, typeOf(registry.get<Building>(over).id).brokenAccidents);
        return false;
    }
    breakGlass(registry, player, over, true);
    return true;
}

Outcome landAttack(entt::registry& registry, entt::entity player) {
    Outcome outcome{.worldChanged = false};
    const entt::entity item = weaponInHands(registry, player);
    const Weapon& weapon = weaponOf(registry, player); // he can have put it away since he began
    const entt::entity zombie = zombieInFront(registry, player, weapon.reach);
    if (zombie == entt::null) {
        const entt::entity window = glassInFront(registry, player, weapon.reach);
        if (window == entt::null) return outcome;
        breakGlass(registry, player, window, item == entt::null);
        outcome.worldChanged = true;
        return outcome;
    }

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
