#pragma once
#include "items.h"
#include "skills.h"
#include "stations.h"
#include <entt/entt.hpp>
#include <optional>
#include <string>
#include <vector>

// Making items out of other items. The recipes come from assets/data/recipes.json.

struct Recipe {
    struct Part {
        ItemId item;
        int count;
    };
    std::string id, name, category;
    std::vector<Part> ingredients;  // are used up
    std::vector<std::string> tools; // are not. Each is one of the "uses" of an item, so any item with it will do
    std::optional<StationId> station; // it has to be in reach. Without one, it is made by hand
    std::optional<SkillId> skill;
    int level = 0;                    // of the skill, at least
    float experience = 0;             // for the skill, when it is finished
    float seconds;
    std::vector<Part> makes;
};

void loadRecipes(); // after the items, skills and stations. Throws if there is a mistake in the file
const std::vector<Recipe>& allRecipes(); // in the order of the file. A recipe's number is its place in here

// On a player who is making something.
struct Crafting {
    int recipe;     // its number
    float time = 0; // seconds since the start
};

// --- Questions

// What can be used: everything carried, on the ground in reach, or inside a container in reach.
// Not what the player wears, and no bags that still have something in them.
std::vector<entt::entity> usableItems(const entt::registry& registry, entt::entity player);
int countOf(const entt::registry& registry, const std::vector<entt::entity>& usable, ItemId id);
bool hasTool(const entt::registry& registry, const std::vector<entt::entity>& usable, const std::string& use);
bool hasLevel(const entt::registry& registry, entt::entity player, const Recipe& recipe);
bool canCraft(const entt::registry& registry, entt::entity player, const std::vector<entt::entity>& usable, const Recipe& recipe);

// --- Actions

// Uses up the ingredients and makes the result, all at once. Returns false if canCraft doesn't allow it.
bool craft(entt::registry& registry, entt::entity player, const Recipe& recipe);
