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

entt::entity fasterTool(const entt::registry& registry, entt::entity player, std::vector<entt::entity> usable, const std::string& use) {
    std::erase_if(usable, [&](entt::entity item) { return !isCarried(registry, player, item); });
    return bestTool(registry, usable, use); // nothing has an empty use
}

float craftSeconds(const entt::registry& registry, entt::entity player, const std::vector<entt::entity>& usable, const Recipe& recipe) {
    float seconds = recipe.seconds * slownessOf(registry, player, recipe.tools);
    if (const entt::entity tool = fasterTool(registry, player, usable, recipe.fasterWith); tool != entt::null)
        seconds *= std::min(0.5f * slownessWith(registry, tool), 1.0f); // a blunt one doesn't help
    return seconds;
}

void craft(entt::registry& registry, entt::entity player, const Recipe& recipe) {
    std::vector<entt::entity> usable = usableItems(registry, player);
    // A head that gets a new handle stays as worn and as sharp as it is. useUp takes the first one too.
    auto oldHead = [&](const ItemType& type) -> std::optional<Durability> {
        for (const Work::Part& part : recipe.materials)
            for (entt::entity item : usable)
                if (typeOf(part.item).id == type.head && registry.get<Item>(item).id == part.item && registry.all_of<Durability>(item)) return registry.get<Durability>(item);
        return {};
    };
    std::vector<std::optional<Durability>> heads;
    for (const Work::Part& part : recipe.makes) heads.push_back(oldHead(typeOf(part.item)));
    for (const Work::Part& part : recipe.materials) useUp(registry, usable, part.item, part.count);
    for (size_t i = 0; i < recipe.makes.size(); ++i)
        for (entt::entity item : addItems(registry, recipe.makes[i].item, recipe.makes[i].count)) {
            if (Durability* durability = registry.try_get<Durability>(item); durability && heads[i]) durability->head = heads[i]->left, durability->sharp = heads[i]->sharp;
            store(registry, player, item);
        }
}
