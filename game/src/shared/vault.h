#pragma once
#include <entt/entt.hpp>

// Close to something Vaultable and facing it, starts to jump over it.
void startVault(entt::registry& registry, entt::entity player);
// Moves a player who is jumping, until he lands.
void vault(entt::registry& registry, entt::entity player, float seconds);
