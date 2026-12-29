#pragma once
#include "shared/appearance.h"
#include "shared/zombies.h"
#include <engine/scene/components.h>

// What zombies do. There can be many, so they are plain data and not Behaviors.

entt::entity addZombie(entt::registry& registry, ZombieId id, const Transform& place); // it looks like anyone, and wears the clothes of its type
entt::entity addZombie(entt::registry& registry, ZombieId id, const Transform& place, const Appearance& look, const std::vector<entt::entity>& items);
void addDeadZombie(entt::registry& registry, ZombieId id, const Transform& place, const Appearance& look, const std::vector<entt::entity>& items); // when a world is loaded

// On the body of someone who died with the sickness of the zombies. It gets up as one of them.
struct Rising {
    ZombieId id;
    float left = 30; // seconds
};
bool riseBodies(entt::registry& registry, float seconds); // every tick. True if one got up

bool moveZombies(entt::registry& registry); // every tick. They can hurt players. True if they broke something, or nearly
bool isInDanger(const entt::registry& registry, entt::entity player); // a zombie close by is after him

// Pushes it away from the player, in units. True if it died: then it is a body that lies there.
bool hurtZombie(entt::registry& registry, entt::entity zombie, entt::entity player, float damage, float push);

ZombieState stateOf(const Zombie& zombie, const Transform& transform);
