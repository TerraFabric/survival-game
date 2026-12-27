#pragma once
#include <entt/entt.hpp>

// Whose Controls say so, close to something Vaultable and facing it, starts to jump over it.
void startVault(entt::registry& registry);
// Moves whoever is jumping. movePlayers leaves them alone until they land.
void vault(entt::registry& registry, float seconds);
