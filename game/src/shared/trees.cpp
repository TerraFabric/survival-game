#include "trees.h"
#include <stdexcept>

static std::vector<TreeType> types; // in the order of the file

static TreeType readType(Entry& entry) {
    TreeType type;
    type.id = entry.id;
    type.name = entry.text("name");
    type.tools = entry.texts("tools");
    type.hits = entry.count("hits");
    type.seconds = entry.number("seconds");
    type.drops = readParts(entry, "drops");
    if (entry.has("leafColor")) type.leafColor = entry.color(entry.get("leafColor", Json::List));
    type.skill = readSkill(entry);

    Entry experience = entry.inside("experience");
    type.hitExperience = experience.number("hit");
    type.felledExperience = experience.number("felled");
    experience.checkNames();
    if (entry.has("alsoTrains")) {
        Entry also = entry.inside("alsoTrains");
        type.alsoTrains = readSkill(also);
        type.alsoExperience = also.number("hit");
        type.alsoBelow = also.count("belowLevel");
        also.checkNames();
    }
    type.accidents = readAccidents(entry, "accidents");
    if (entry.has("fallsOn")) {
        Entry falls = entry.inside("fallsOn");
        type.length = falls.number("length");
        type.crushes = readAccidents(falls, "accidents");
        falls.checkNames();
    }
    return type;
}

void loadTrees() {
    types.clear();
    readDataFile("trees.json", [](Entry& entry) { types.push_back(readType(entry)); });
}

int treeTypeCount() { return int(types.size()); }
const TreeType& typeOf(TreeId id) { return types[int(id)]; }

TreeId findTree(const std::string& id) {
    for (int i = 0; i < treeTypeCount(); ++i)
        if (types[i].id == id) return TreeId(i);
    throw std::runtime_error("There is no tree \"" + id + "\" in trees.json");
}

std::string chopProblem(const entt::registry& registry, entt::entity player, const std::vector<entt::entity>& usable, entt::entity entity) {
    const Tree& tree = registry.get<Tree>(entity);
    if (tree.falling) return "It is falling";
    if (!isInReach(registry, player, entity)) return "Too far away";
    for (const std::string& use : typeOf(tree.id).tools)
        if (!hasTool(registry, usable, use)) return "You need something for " + use;
    return "";
}

float chopSeconds(const entt::registry& registry, entt::entity player, const TreeType& type) {
    return type.seconds * slownessOf(registry, player, type.tools) / withSkill(registry, player, type.skill, 2.5f);
}
