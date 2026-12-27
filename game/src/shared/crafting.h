#pragma once
#include "work.h"

// Making items out of other items. The recipes come from assets/data/recipes.json.

struct Recipe : Work {
    std::string station; // a building with this station has to be in reach. Empty: it is made by hand
    std::vector<Part> makes;
};

void loadRecipes(); // after the items, skills and buildings. Throws if there is a mistake in the file
const std::vector<Recipe>& allRecipes(); // in the order of the file. A recipe's number is its place in here

// Why he can't make it now, or an empty text if he can.
std::string craftProblem(const entt::registry& registry, entt::entity player, const std::vector<entt::entity>& usable, const Recipe& recipe);
void craft(entt::registry& registry, entt::entity player, const Recipe& recipe); // all at once. Ask craftProblem first
