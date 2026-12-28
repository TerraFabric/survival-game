#pragma once
#include "items.h"
#include "skills.h"
#include "work.h"
#include <set>

// Which recipes and buildings a player knows how to make. The "learn" of each says how it becomes known:
// from the start, by reaching a level in its skill, or by reading an item that has it in its "teaches".
// Knowing something is not enough to make it: the level, tools and materials are separate.

// On every player.
struct Known {
    std::set<std::string> ids; // of recipes and buildings together, so those can't have the same id
};

void loadKnowledge(); // after all other files. Throws if something can never be learned, or doesn't exist

bool canBeLearned(const std::string& id); // false too if there is no such recipe or building
bool knows(const entt::registry& registry, entt::entity player, const Work& work);
bool teachesSomethingNew(const entt::registry& registry, entt::entity player, ItemId item);
float readingSeconds(ItemId item);

void learnFromSkills(entt::registry& registry, entt::entity player); // also what everyone knows from the start
// Adds experience, and also what he knows with a new level. Returns true if the level went up.
bool gainExperience(entt::registry& registry, entt::entity player, SkillId skill, float amount);
void learnFromReading(entt::registry& registry, entt::entity player, ItemId item);
std::string workName(const std::string& id); // of a recipe or building, for the interface
