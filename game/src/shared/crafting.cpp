#include "crafting.h"
#include "building.h"
#include "knowledge.h"
#include <algorithm>

static std::vector<Recipe> recipes;

static Recipe readRecipe(Entry& entry) {
    Recipe recipe;
    readWork(entry, "ingredients", recipe);
    if (entry.has("station")) recipe.station = entry.text("station");
    if (!recipe.station.empty() && stationName(recipe.station).empty())
        entry.fail("no building has \"" + recipe.station + "\" as its \"station\"");
    recipe.makes = readParts(entry, "makes");
    if (entry.has("fasterWith")) recipe.fasterWith = entry.text("fasterWith");
    return recipe;
}

void loadRecipes() {
    recipes.clear();
    readDataFile("recipes.json", [](Entry& entry) { recipes.push_back(readRecipe(entry)); });
}

const std::vector<Recipe>& allRecipes() { return recipes; }

std::string craftProblem(const entt::registry& registry, entt::entity player, const std::vector<entt::entity>& usable, const Recipe& recipe) {
    if (!knows(registry, player, recipe)) return "You don't know how to make that";
    if (!hasLevel(registry, player, recipe)) return "Your skill is too low";
    if (!recipe.station.empty() && !stationInReach(registry, player, recipe.station)) return "You need this in reach: " + stationName(recipe.station);
    if (!hasTools(registry, usable, recipe)) return "A tool is missing";
    for (const Work::Part& part : recipe.materials)
        if (countOf(registry, usable, part.item) < part.count) return "Not enough of this: " + typeOf(part.item).name;
    return "";
}

bool hasFasterTool(const entt::registry& registry, entt::entity player, const std::vector<entt::entity>& usable, const Recipe& recipe) {
    if (recipe.fasterWith.empty()) return false;
    const entt::entity tool = bestTool(registry, usable, recipe.fasterWith);
    return tool != entt::null && isCarried(registry, player, tool);
}

float craftSeconds(const entt::registry& registry, entt::entity player, const std::vector<entt::entity>& usable, const Recipe& recipe) {
    float seconds = recipe.seconds * slownessOf(registry, player, recipe.tools);
    if (hasFasterTool(registry, player, usable, recipe)) seconds *= std::min(0.5f * slownessWith(registry, bestTool(registry, usable, recipe.fasterWith)), 1.0f); // a blunt one doesn't help
    return seconds;
}

void craft(entt::registry& registry, entt::entity player, const Recipe& recipe) {
    std::vector<entt::entity> usable = usableItems(registry, player);
    for (const Work::Part& part : recipe.materials) useUp(registry, usable, part.item, part.count);
    for (const Work::Part& part : recipe.makes)
        for (entt::entity item : addItems(registry, part.item, part.count)) store(registry, player, item);
}
