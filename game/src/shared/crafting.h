#pragma once
#include "work.h"

// Making items out of other items. The recipes come from assets/data/recipes.json.

struct Recipe : Work {
    std::string station; // a building with this station has to be in reach. Empty: it is made by hand
    std::vector<Part> makes;
    std::string fasterWith; // one of the "uses" of an item: carrying a sharp one halves the time. Empty: nothing helps
};

void loadRecipes(); // after the items, skills and buildings. Throws if there is a mistake in the file
const std::vector<Recipe>& allRecipes(); // in the order of the file. A recipe's number is its place in here

// Why he can't make it now, or an empty text if he can.
std::string craftProblem(const entt::registry& registry, entt::entity player, const std::vector<entt::entity>& usable, const Recipe& recipe);
// The best thing he carries that makes it faster, or null. One on the ground doesn't count, because he doesn't pick it up for this.
entt::entity fasterTool(const entt::registry& registry, entt::entity player, std::vector<entt::entity> usable, const std::string& use);
float craftSeconds(const entt::registry& registry, entt::entity player, const std::vector<entt::entity>& usable, const Recipe& recipe);
void craft(entt::registry& registry, entt::entity player, const Recipe& recipe); // all at once. Ask craftProblem first
