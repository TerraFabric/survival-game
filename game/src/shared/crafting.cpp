#include "crafting.h"
#include "building.h"
#include <algorithm>
#include <stdexcept>

static std::vector<Recipe> recipes;

static Recipe readRecipe(Entry& entry) {
    Recipe recipe;
    recipe.id = entry.id;
    recipe.name = entry.text("name");
    recipe.category = entry.text("category");
    readWork(entry, "ingredients", recipe);
    if (entry.has("station")) recipe.station = entry.text("station");
    if (!recipe.station.empty() && stationName(recipe.station).empty())
        entry.fail("no building has \"" + recipe.station + "\" as its \"station\"");
    recipe.makes = readParts(entry, "makes");
    return recipe;
}

void loadRecipes() {
    recipes.clear();
    readDataFile("recipes.json", [](Entry& entry) { recipes.push_back(readRecipe(entry)); });

    // You only get better by doing, so every skill needs something to begin with.
    for (const Recipe& recipe : recipes) {
        auto isFirst = [&](const Recipe& other) { return other.skill == recipe.skill && other.level == 0; };
        if (recipe.skill && std::none_of(recipes.begin(), recipes.end(), isFirst))
            throw std::runtime_error("recipes.json: " + typeOf(*recipe.skill).name + " needs a recipe at level 0, or nobody could start with it");
    }
}

const std::vector<Recipe>& allRecipes() { return recipes; }

bool canCraft(const entt::registry& registry, entt::entity player, const std::vector<entt::entity>& usable, const Recipe& recipe) {
    if (!hasLevel(registry, player, recipe) || !hasTools(registry, usable, recipe)) return false;
    if (!recipe.station.empty() && !stationInReach(registry, player, recipe.station)) return false;
    return std::all_of(recipe.materials.begin(), recipe.materials.end(),
                       [&](const Work::Part& part) { return countOf(registry, usable, part.item) >= part.count; });
}

void craft(entt::registry& registry, entt::entity player, const Recipe& recipe) {
    std::vector<entt::entity> usable = usableItems(registry, player);
    for (const Work::Part& part : recipe.materials) useUp(registry, usable, part.item, part.count);
    for (const Work::Part& part : recipe.makes)
        for (entt::entity item : addItems(registry, part.item, part.count)) store(registry, player, item);
}
