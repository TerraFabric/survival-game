#pragma once
#include "items.h"

// Hitting with what someone has in his hands. The player only swings here, on the server and on his own computer.
// What he hits is decided by the server, see server/combat.h. What a weapon can do is the "weapon" of its item.

// On a player who is swinging right now, and removed at the end. He stands still for it.
struct Attack {
    Weapon::Way way;
    float time = 0, seconds; // of the whole swing
    bool landed = false; // the server has looked what he hit
};
const float attackLands = 0.45f; // the part of the swing where it hits. The clips in make_survivor.py are made for it

entt::entity weaponInHands(const entt::registry& registry, entt::entity player); // null if there is none, and then he pushes
const Weapon& weaponOf(const entt::registry& registry, entt::entity player);     // that one, or his bare hands

void startAttack(entt::registry& registry, entt::entity player, float angle); // where he hits, around y. Does nothing during another one
bool swing(entt::registry& registry, entt::entity player, float seconds);     // goes on with it. False if he isn't
