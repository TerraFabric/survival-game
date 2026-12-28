#include "combat.h"
#include "needs.h"
#include <engine/scene/components.h>

static const Weapon bareHands{.way = Weapon::Shove, .damage = 4, .reach = 1.1f, .seconds = 0.9f, .push = 0.9f};

entt::entity weaponInHands(const entt::registry& registry, entt::entity player) {
    const Carrier* carrier = registry.try_get<Carrier>(player);
    if (!carrier || carrier->containers.empty()) return entt::null;
    for (entt::entity item : registry.get<Container>(carrier->containers.front()).items) // the first one is the hands
        if (registry.get<Item>(item).type().weapon) return item;
    return entt::null;
}

const Weapon& weaponOf(const entt::registry& registry, entt::entity player) {
    const entt::entity item = weaponInHands(registry, player);
    return item == entt::null ? bareHands : *registry.get<Item>(item).type().weapon;
}

void startAttack(entt::registry& registry, entt::entity player, float angle) {
    if (registry.all_of<Attack>(player)) return;
    const Weapon& weapon = weaponOf(registry, player);
    // Slower when he is exhausted, hurt or in a panic, like all work.
    registry.emplace<Attack>(player, Attack{.way = weapon.way, .seconds = weapon.seconds / partLeft(registry, player, Effect::Working)});
    registry.get<Transform>(player).angles.y = angle;
}

bool swing(entt::registry& registry, entt::entity player, float seconds) {
    Attack* attack = registry.try_get<Attack>(player);
    if (!attack) return false;
    attack->time += seconds;
    if (attack->time >= attack->seconds) registry.remove<Attack>(player);
    return true;
}
