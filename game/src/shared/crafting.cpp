#include "crafting.h"
#include "data_file.h"
#include <algorithm>
#include <engine/scene/components.h>
#include <stdexcept>

// --- The recipes

static std::vector<Recipe> recipes;

// Such as { "plank": 1, "nails": 6 }
static std::vector<Recipe::Part> readParts(Entry& entry, const std::string& name) {
    const Json& json = entry.get(name, Json::Object);
    std::vector<Recipe::Part> parts;
    for (size_t i = 0; i < json.names.size(); ++i) {
        int count = entry.count(json.names[i], json.values[i]);
        try {
            parts.push_back({findItem(json.names[i]), count});
        } catch (const std::exception& error) {
            entry.fail(error.what(), json.values[i].line);
        }
    }
    if (parts.empty()) entry.fail("\"" + name + "\" needs at least one item", json.line);
    return parts;
}

static bool someItemHas(const std::string& use) {
    for (int i = 0; i < itemTypeCount(); ++i) {
        const std::vector<std::string>& uses = typeOf(ItemId(i)).uses;
        if (std::find(uses.begin(), uses.end(), use) != uses.end()) return true;
    }
    return false;
}

static Recipe readRecipe(Entry& entry) {
    // Where it is made. Things that are built in the world will be another choice here, with their own fields.
    if (entry.has("kind")) entry.choice("kind", {"hands"});

    Recipe recipe;
    recipe.id = entry.id;
    recipe.name = entry.text("name");
    recipe.category = entry.text("category");
    recipe.ingredients = readParts(entry, "ingredients");
    recipe.tools = entry.texts("tools");
    for (const std::string& use : recipe.tools)
        if (!someItemHas(use)) entry.fail("no item has \"" + use + "\" in its \"uses\"");
    try {
        if (entry.has("station")) recipe.station = findStation(entry.text("station"));
        if (entry.has("skill")) recipe.skill = findSkill(entry.text("skill"));
    } catch (const std::exception& error) {
        entry.fail(error.what());
    }
    if (recipe.skill) { // without one, these two make no sense
        recipe.level = entry.level("level");
        if (recipe.level > maxLevel) entry.fail("the highest \"level\" is " + std::to_string(maxLevel));
        recipe.experience = entry.number("experience");
    }
    recipe.seconds = entry.number("seconds");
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

// --- Questions

std::vector<entt::entity> usableItems(const entt::registry& registry, entt::entity player) {
    std::vector<entt::entity> usable;
    auto add = [&](entt::entity item) {
        const Container* container = registry.try_get<Container>(item);
        if (!container || container->items.empty()) usable.push_back(item);
    };
    auto addContents = [&](entt::entity container) {
        for (entt::entity item : registry.get<Container>(container).items) add(item);
    };

    for (entt::entity container : registry.get<Carrier>(player).containers) addContents(container);
    for (auto [entity, transform, item] : registry.view<const Transform, const Item>().each())
        if (isInReach(registry, player, entity)) add(entity);
    for (auto [entity, transform, container] : registry.view<const Transform, const Container>().each())
        if (isInReach(registry, player, entity)) addContents(entity);
    return usable;
}

int countOf(const entt::registry& registry, const std::vector<entt::entity>& usable, ItemId id) {
    int count = 0;
    for (entt::entity entity : usable)
        if (const Item& item = registry.get<Item>(entity); item.id == id) count += item.count;
    return count;
}

bool hasTool(const entt::registry& registry, const std::vector<entt::entity>& usable, const std::string& use) {
    return std::any_of(usable.begin(), usable.end(), [&](entt::entity entity) {
        const std::vector<std::string>& uses = registry.get<Item>(entity).type().uses;
        return std::find(uses.begin(), uses.end(), use) != uses.end();
    });
}

bool hasLevel(const entt::registry& registry, entt::entity player, const Recipe& recipe) {
    const Skills* skills = registry.try_get<Skills>(player); // a client gets these a moment after the player
    return !recipe.skill || (skills && (*skills)[*recipe.skill].level >= recipe.level);
}

bool canCraft(const entt::registry& registry, entt::entity player, const std::vector<entt::entity>& usable, const Recipe& recipe) {
    if (!hasLevel(registry, player, recipe)) return false;
    if (recipe.station && !stationInReach(registry, player, *recipe.station)) return false;
    for (const Recipe::Part& part : recipe.ingredients)
        if (countOf(registry, usable, part.item) < part.count) return false;
    for (const std::string& use : recipe.tools)
        if (!hasTool(registry, usable, use)) return false;
    return true;
}

// --- Actions

static void useUp(entt::registry& registry, const std::vector<entt::entity>& usable, const Recipe::Part& part) {
    int left = part.count;
    for (entt::entity entity : usable) { // carried things come first
        if (left == 0) return;
        if (!registry.valid(entity) || registry.get<Item>(entity).id != part.item) continue;
        int taken = std::min(left, registry.get<Item>(entity).count);
        left -= taken;
        removeSome(registry, entity, taken);
    }
}

bool craft(entt::registry& registry, entt::entity player, const Recipe& recipe) {
    std::vector<entt::entity> usable = usableItems(registry, player);
    if (!canCraft(registry, player, usable, recipe)) return false;
    for (const Recipe::Part& part : recipe.ingredients) useUp(registry, usable, part);
    for (const Recipe::Part& part : recipe.makes) {
        // Bags and clothes don't stack, so each is an item of its own.
        bool single = typeOf(part.item).holds > 0;
        for (int i = 0; i < (single ? part.count : 1); ++i)
            store(registry, player, addItem(registry, part.item, single ? 1 : part.count));
    }
    return true;
}
