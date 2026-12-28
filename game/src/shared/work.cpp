#include "work.h"
#include <algorithm>
#include <engine/scene/components.h>

// --- Reading the files

std::vector<Work::Part> readParts(Entry& entry, const std::string& name) {
    const Json& json = entry.get(name, Json::Object);
    std::vector<Work::Part> parts;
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

std::vector<std::string> readTools(Entry& entry) {
    std::vector<std::string> tools = entry.texts("tools");
    for (const std::string& use : tools)
        if (!someItemHas(use)) entry.fail("no item has \"" + use + "\" in its \"uses\"");
    return tools;
}

SkillId readSkill(Entry& entry) {
    std::string id = entry.text("skill");
    try {
        return findSkill(id);
    } catch (const std::exception& error) {
        entry.fail(error.what());
    }
}

static Work::Learn readLearn(Entry& entry) {
    if (entry.isText("learn")) {
        entry.choice("learn", {"start"});
        return {.fromStart = true};
    }
    Entry how = entry.inside("learn");
    Work::Learn learn{.level = how.level("level"), .reading = how.yes("reading")};
    how.checkNames();
    if (!learn.level && !learn.reading) entry.fail("\"learn\" should be \"start\", or have a \"level\", \"reading\": true, or both");
    if (learn.level > maxLevel) entry.fail("the highest \"level\" is " + std::to_string(maxLevel));
    return learn;
}

void readWork(Entry& entry, const std::string& materialsName, Work& work) {
    work.id = entry.id;
    work.name = entry.text("name");
    work.category = entry.text("category");
    if (entry.has("learn")) work.learn = readLearn(entry);
    if (work.learn.level && !entry.has("skill")) entry.fail("it is learned at a level, so it also needs a \"skill\"");
    work.materials = readParts(entry, materialsName);
    work.tools = readTools(entry);
    if (entry.has("skill")) {
        work.skill = readSkill(entry);
        work.level = entry.level("level"); // these two make no sense without a skill
        if (work.level > maxLevel) entry.fail("the highest \"level\" is " + std::to_string(maxLevel));
        work.experience = entry.number("experience");
    }
    work.seconds = entry.number("seconds");
    work.accidents = readAccidents(entry, "accidents");
}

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

bool hasLevel(const entt::registry& registry, entt::entity player, const Work& work) {
    const Skills* skills = registry.try_get<Skills>(player); // a client gets these a moment after the player
    return !work.skill || (skills && (*skills)[*work.skill].level >= work.level);
}

bool hasTools(const entt::registry& registry, const std::vector<entt::entity>& usable, const Work& work) {
    return std::all_of(work.tools.begin(), work.tools.end(), [&](const std::string& use) { return hasTool(registry, usable, use); });
}

// --- Actions

int useUp(entt::registry& registry, const std::vector<entt::entity>& usable, ItemId id, int count) {
    int left = count;
    for (entt::entity entity : usable) { // carried things come first
        if (left == 0) break;
        if (!registry.valid(entity) || registry.get<Item>(entity).id != id) continue; // an earlier call can have used it up
        int taken = std::min(left, registry.get<Item>(entity).count);
        left -= taken;
        removeSome(registry, entity, taken);
    }
    return count - left;
}
