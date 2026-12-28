#include "tool_care.h"
#include <algorithm>
#include <cmath>

const std::string sharpeningBlades = "sharpening blades";

// A worn blade can't get as sharp as a new one: with a condition of 60%, it gets 60% sharp. Rounded up, so never 0.
static int sharpest(const entt::registry& registry, entt::entity blade) {
    const ItemType& type = registry.get<Item>(blade).type();
    return int(std::ceil(float(type.sharpness) * float(registry.get<Durability>(blade).left) / float(type.durability)));
}

std::string sharpenProblem(const entt::registry& registry, entt::entity player, const std::vector<entt::entity>& usable, entt::entity item) {
    if (!canReach(registry, player, item)) return "Too far away";
    if (sharpnessOf(registry, item) >= 1) return "It is already sharp";
    if (registry.get<Durability>(item).sharp >= sharpest(registry, item)) return "It is too worn to get sharper. Repair it first";
    return hasTool(registry, usable, sharpeningBlades) ? "" : "You need something for " + sharpeningBlades + ", such as a stone";
}

std::string repairProblem(const entt::registry& registry, entt::entity player, const std::vector<entt::entity>& usable, entt::entity item) {
    if (!canReach(registry, player, item)) return "Too far away";
    if (registry.get<Durability>(item).left >= registry.get<Item>(item).type().durability) return "It is as good as new";
    for (const Work::Part& part : repairMaterials(registry.get<Item>(item).type()))
        if (countOf(registry, usable, part.item) < part.count) return "Not enough of this: " + typeOf(part.item).name;
    return "";
}

std::vector<Work::Part> repairMaterials(const ItemType& type) {
    std::vector<Work::Part> parts;
    for (const ItemType::Material& material : type.repair) parts.push_back({findItem(material.item), material.count});
    return parts;
}

int repairGain(const entt::registry& registry, entt::entity item) {
    const float first = 0.5f, next = 0.8f; // the first time gives back half of a new one, and each later time a fifth less than the one before
    const float part = first * std::pow(next, float(registry.get<Durability>(item).repaired));
    return std::max(int(part * float(registry.get<Item>(item).type().durability)), 1);
}

void sharpen(entt::registry& registry, entt::entity blade) { registry.get<Durability>(blade).sharp = sharpest(registry, blade); }

void repair(entt::registry& registry, entt::entity player, entt::entity tool) {
    const ItemType& type = registry.get<Item>(tool).type();
    const std::vector<entt::entity> usable = usableItems(registry, player);
    for (const Work::Part& part : repairMaterials(type)) useUp(registry, usable, part.item, part.count);
    const int gain = repairGain(registry, tool);
    Durability& durability = registry.get<Durability>(tool);
    durability.left = std::min(durability.left + gain, type.durability);
    ++durability.repaired;
}
