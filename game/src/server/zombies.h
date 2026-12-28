#pragma once
#include "shared/zombies.h"
#include <engine/scene/components.h>

// What zombies do. There can be many, so they are plain data and not Behaviors.

entt::entity addZombie(entt::registry& registry, ZombieId id, const Transform& place);
void addDeadZombie(entt::registry& registry, ZombieId id, const Transform& place, const std::vector<entt::entity>& items); // when a world is loaded

void moveZombies(entt::registry& registry); // every tick. They can hurt players
bool isInDanger(const entt::registry& registry, entt::entity player); // a zombie close by is after him

// Pushes it away from the player, in units. True if it died: then it is a body that lies there.
bool hurtZombie(entt::registry& registry, entt::entity zombie, entt::entity player, float damage, float push);

ZombieState stateOf(const Zombie& zombie, const Transform& transform);
