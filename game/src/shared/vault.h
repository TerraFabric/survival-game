#pragma once
#include "components.h"
#include <entt/entt.hpp>

// Close to something Vaultable and facing it, starts to jump over it.
void startVault(entt::registry& registry, entt::entity player);
glm::vec3 placeIn(const Vault& vault); // where he is now. Vault::time says how far he got
float secondsOf(const Vault& vault);   // until he can walk again
// Moves a player who is jumping, until he lands.
void vault(entt::registry& registry, entt::entity player, float seconds);
