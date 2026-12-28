#include "player.h"
#include "movement.h"
#include "vault.h"
#include <engine/physics/collider.h>
#include <engine/scene/components.h>

PlayerState stateOf(const entt::registry& registry, entt::entity entity) {
    const Transform& transform = registry.get<Transform>(entity);
    const Player& player = registry.get<Player>(entity);
    const Vault* vault = registry.try_get<Vault>(entity);
    const Attack* attack = registry.try_get<Attack>(entity);
    return {transform.position, transform.angles.y, player.speed, player.running, player.dead, vault != nullptr, vault ? *vault : Vault{},
            attack != nullptr, attack ? *attack : Attack{}};
}

void setState(entt::registry& registry, entt::entity entity, const PlayerState& state) {
    Transform& transform = registry.get<Transform>(entity);
    transform.position = state.position;
    transform.angles.y = state.angle;
    Player& player = registry.get<Player>(entity);
    player.speed = state.speed;
    player.running = state.running;
    player.dead = state.dead;
    if (state.vaulting) registry.emplace_or_replace<Vault>(entity, state.vault);
    else registry.remove<Vault>(entity);
    if (state.attacking) registry.emplace_or_replace<Attack>(entity, state.attack);
    else registry.remove<Attack>(entity);
}

void stepPlayer(entt::registry& registry, entt::entity player, const Command& command) {
    if (registry.get<Player>(player).dead) return;
    if (command.vault && !registry.all_of<Attack>(player)) startVault(registry, player);
    vault(registry, player, command.seconds);
    if (registry.all_of<Vault>(player)) return; // still in the air, where nothing is in the way
    const bool falls = isFalling(registry, player); // then there is nothing to walk on
    if (command.attack && command.look && !falls) startAttack(registry, player, command.angle);
    if (swing(registry, player, command.seconds) || falls) stopWalking(registry, player);
    else movePlayer(registry, player, command);
    collide(registry, player);
    keepOnMap(registry, player);
    findFooting(registry, player, command.seconds);
}
