#pragma once
#include <entt/entt.hpp>

class Input;

// With Space, close to something Vaultable and facing it, the player starts to jump over it.
void startVault(entt::registry& registry, const Input& input, float mapSize);
// Moves whoever is jumping. movePlayer leaves them alone until they land.
void vault(entt::registry& registry, float seconds);
