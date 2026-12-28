#pragma once
#include "combat.h"
#include "commands.h"
#include "components.h"

// Everything that changes when a player moves. The server sends it 20 times per second.
struct PlayerState {
    glm::vec3 position;
    float angle;
    float speed;
    bool running;
    bool dead;
    bool vaulting;
    Vault vault; // only counts when vaulting
    bool attacking;
    Attack attack; // the same
};
PlayerState stateOf(const entt::registry& registry, entt::entity player);
void setState(entt::registry& registry, entt::entity player, const PlayerState& state);

// Carries out one command. The server does this for everyone, and each client for its own player.
// The same state and the same command always give the same result.
void stepPlayer(entt::registry& registry, entt::entity player, const Command& command);
