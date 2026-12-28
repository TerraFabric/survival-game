#pragma once
#include "shared/commands.h"
#include <entt/entt.hpp>

// What the debug window can do, see client/debug. Only for the player who runs the world: Server::receive makes sure of that.

// On a player who switched these on. They are gone when he leaves.
struct Unhurt {}; // every tick, he is healed
struct Unseen {}; // zombies don't notice him

void heal(entt::registry& registry, entt::entity player); // no wounds, no bandages and no sickness
bool isValid(const DebugAction& action);
void carryOut(entt::registry& registry, entt::entity player, const DebugAction& action); // all but SetHour, because the server has the time
