#pragma once
#include "shared/commands.h"
#include <entt/entt.hpp>
#include <string>
#include <vector>

// The rule that every task follows: first take what it needs, one thing after the other, and then do the work.
// Tools and things to read have to be in the hands. Materials can be anywhere on the player.

struct Grab {
    entt::entity item;
    int count; // of a stack
};

// What he still has to take. Empty if the work can begin. It looks at the world each time, so nothing has to be remembered.
std::vector<Grab> thingsToGrab(const entt::registry& registry, entt::entity player, const Task& task);
std::string grabProblem(const entt::registry& registry, entt::entity player, const Task& task, const std::vector<Grab>& grabs); // empty if he can carry them all
float handleSeconds(const entt::registry& registry, const Grab& grab); // to take it, move it or put it down. Depends on its type and weight

// Puts it in his hands, and first puts away what is in the way there. Returns where it is now: it can have joined a stack.
// Null if there was no room.
entt::entity grab(entt::registry& registry, entt::entity player, const Task& task, const Grab& grab);
