#include "tool_care.h"
#include <algorithm>
#include <cmath>
#include <engine/scene/components.h>

std::vector<SharpeningWay> sharpeningWays() {
    std::vector<SharpeningWay> ways;
    for (int i = 0; i < itemTypeCount(); ++i)
        if (const ItemType& type = typeOf(ItemId(i)); type.sharpens) ways.push_back({.how = *type.sharpens, .name = type.name, .item = ItemId(i)});
    for (int i = 0; i < buildingTypeCount(); ++i)
        if (const BuildingType& type = typeOf(BuildingId(i)); type.sharpens) ways.push_back({.how = *type.sharpens, .name = type.name, .building = BuildingId(i)});
    return ways;
}

entt::entity closestOf(const entt::registry& registry, entt::entity player, BuildingId id) {
    entt::entity closest = entt::null;
    float least = 0;
    for (auto [entity, transform, building] : registry.view<const Transform, const Building>().each()) {
        const float distance = glm::distance(transform.position, registry.get<Transform>(player).position);
        if (building.id != id || (closest != entt::null && distance >= least)) continue;
        closest = entity;
        least = distance;
    }
    return closest;
}

// The part with the edge is the head, if it has one, and else the whole tool.
static int& edgeLeft(const ItemType& type, Durability& durability) { return type.head.empty() ? durability.left : durability.head; }
static int edgeMost(const ItemType& type) { return type.head.empty() ? type.durability : typeOf(findItem(type.head)).durability; }

// A worn blade can't get as sharp as a new one: with a condition of 60%, it gets 60% sharp. Rounded up, so never 0.
static int sharpest(const ItemType& type, Durability durability) {
    return type.sharpness ? int(std::ceil(float(type.sharpness) * float(edgeLeft(type, durability)) / float(edgeMost(type)))) : 0;
}

std::string sharpenProblem(const entt::registry& registry, entt::entity player, const std::vector<entt::entity>& usable, entt::entity blade, const SharpeningWay& way) {
    if (!canReach(registry, player, blade)) return "Too far away";
    if (sharpnessOf(registry, blade) >= 1) return "It is already sharp";
    const ItemType& type = registry.get<Item>(blade).type();
    const Durability& durability = registry.get<Durability>(blade);
    if (durability.sharp >= sharpest(type, durability)) return "It is too worn to get sharper";
    if (way.item) return countOf(registry, usable, *way.item) > 0 ? "" : "You need this: " + way.name;
    const entt::entity place = closestOf(registry, player, *way.building);
    return place != entt::null && isInReach(registry, player, place) ? "" : "You need this in reach: " + way.name;
}

static const Mending& mendingOf(const ItemType& type, int way) { return *typeOf(findItem(type.repair[way])).mends; }

std::string repairProblem(const entt::registry& registry, entt::entity player, const std::vector<entt::entity>& usable, entt::entity tool, int way) {
    if (!canReach(registry, player, tool)) return "Too far away";
    const ItemType& type = registry.get<Item>(tool).type();
    if (registry.get<Durability>(tool).left >= type.durability) return "It is as good as new";
    const Skills* skills = registry.try_get<Skills>(player); // a client gets these a moment after the player
    const int level = mendingOf(type, way).level;
    if (!skills || (*skills)[maintenanceSkill()].level < level) return "You need level " + std::to_string(level) + " of " + typeOf(maintenanceSkill()).name;
    const Work::Part part = repairMaterial(type, way);
    return countOf(registry, usable, part.item) < part.count ? "Not enough of this: " + typeOf(part.item).name : "";
}

Work::Part repairMaterial(const ItemType& type, int way) { return {findItem(type.repair[way]), mendingOf(type, way).count}; }

int repairGain(const entt::registry& registry, entt::entity player, entt::entity tool, int way) {
    const ItemType& type = registry.get<Item>(tool).type();
    const float again = std::pow(0.8f, float(registry.get<Durability>(tool).repaired)); // a fifth less than the time before
    const float part = mendingOf(type, way).gives * withSkill(registry, player, maintenanceSkill(), 1.5f) * again;
    return std::max(int(part * float(type.durability)), 1);
}

float repairRisk(const entt::registry& registry, entt::entity player, entt::entity tool, int way) {
    const float worse = 0.02f * float(registry.get<Durability>(tool).repaired); // it has been taped so often
    const float risk = mendingOf(registry.get<Item>(tool).type(), way).fails + worse;
    return std::min(risk * withSkill(registry, player, maintenanceSkill(), 0.2f), 0.9f);
}

float slipRisk(const entt::registry& registry, entt::entity player, const Sharpening& how) {
    return how.slips * withSkill(registry, player, maintenanceSkill(), 0.2f);
}

float wearRisk(const entt::registry& registry, entt::entity player) { return withSkill(registry, player, maintenanceSkill(), 0.5f); }

float sharpen(entt::registry& registry, entt::entity blade) {
    const float before = sharpnessOf(registry, blade);
    Durability& durability = registry.get<Durability>(blade);
    durability.sharp = sharpest(registry.get<Item>(blade).type(), durability);
    return sharpnessOf(registry, blade) - before;
}

void slip(entt::registry& registry, entt::entity blade) {
    const ItemType& type = registry.get<Item>(blade).type();
    Durability& durability = registry.get<Durability>(blade);
    int& left = edgeLeft(type, durability);
    left = std::max(left - std::max(edgeMost(type) / 20, 1), 1); // never breaks by it
    durability.sharp = std::min(durability.sharp, sharpest(type, durability));
}

void repair(entt::registry& registry, entt::entity player, entt::entity tool, int way, bool works) {
    const ItemType& type = registry.get<Item>(tool).type();
    const int gain = repairGain(registry, player, tool, way);
    const Work::Part part = repairMaterial(type, way);
    useUp(registry, usableItems(registry, player), part.item, part.count);
    Durability& durability = registry.get<Durability>(tool);
    if (works) durability.left = std::min(durability.left + gain, type.durability);
    ++durability.repaired; // also when it failed: that doesn't make the next time easier
}

std::string wearOut(entt::registry& registry, entt::entity player, entt::entity tool) {
    Durability* durability = registry.try_get<Durability>(tool);
    if (!durability) return "";
    const ItemType& type = registry.get<Item>(tool).type();
    const bool isBlunt = durability->sharp * 3 < sharpest(type, *durability); // less than a third of what it can be
    durability->sharp = std::max(durability->sharp - 1, 0);
    --durability->left;
    if (isBlunt) --edgeLeft(type, *durability);
    const bool hasEdge = edgeMost(type) == 0 || edgeLeft(type, *durability) > 0; // a head without durability never breaks
    if (durability->left > 0 && hasEdge) return "";

    const Durability old = *durability;
    removeSome(registry, tool, 1);
    if (type.head.empty() || !hasEdge) return "Your tool broke: " + type.name;
    const entt::entity head = addItem(registry, findItem(type.head), 1);
    if (Durability* own = registry.try_get<Durability>(head)) own->left = old.head, own->sharp = old.sharp;
    store(registry, player, head);
    return "The handle broke, but you still have this: " + typeOf(findItem(type.head)).name;
}
