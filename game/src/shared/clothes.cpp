#include "clothes.h"
#include "building.h"
#include "tool_care.h"
#include <algorithm>
#include <engine/scene/components.h>
#include <format>

static bool isOver(const entt::registry& registry, entt::entity item, PartId part) {
    if (!registry.all_of<Clothing>(item)) return false;
    const std::vector<PartId>& covers = registry.get<Item>(item).type().garment->covers;
    return std::find(covers.begin(), covers.end(), part) != covers.end();
}

float protection(const entt::registry& registry, entt::entity player, WoundId wound, PartId part) {
    float through = 1; // the chance that it gets through all of them
    for (entt::entity worn : registry.get<Carrier>(player).containers) {
        if (!isOver(registry, worn, part)) continue;
        for (const Garment::Stop& stop : registry.get<Item>(worn).type().garment->stops)
            if (stop.wound == wound) through *= 1 - stop.chance;
    }
    return 1 - through;
}

float filthOver(const entt::registry& registry, entt::entity player, PartId part) {
    float most = 0;
    for (entt::entity worn : registry.get<Carrier>(player).containers)
        if (isOver(registry, worn, part)) {
            const Clothing& clothing = registry.get<Clothing>(worn);
            most = std::max({most, clothing.dirt, clothing.blood});
        }
    return most;
}

Clothing worstClothing(const entt::registry& registry, entt::entity player) {
    Clothing worst;
    for (entt::entity worn : registry.get<Carrier>(player).containers)
        if (const Clothing* clothing = registry.try_get<Clothing>(worn)) worst = {std::max(worst.dirt, clothing->dirt), std::max(worst.blood, clothing->blood)};
    return worst;
}

std::vector<std::string> clothingTexts(const entt::registry& registry, entt::entity item) {
    const Clothing* clothing = registry.try_get<Clothing>(item);
    if (!clothing) return {};
    auto percent = [](float part) { return int(std::round(100 * part)); };
    std::vector<std::string> texts;
    for (const Garment::Stop& stop : registry.get<Item>(item).type().garment->stops)
        texts.push_back(std::format("Stops this: {}, {}%", typeOf(stop.wound).name, percent(stop.chance)));
    if (percent(clothing->dirt) > 0) texts.push_back(std::format("Dirt: {}%", percent(clothing->dirt)));
    if (percent(clothing->blood) > 0) texts.push_back(std::format("Blood: {}%", percent(clothing->blood)));
    if (std::max(clothing->dirt, clothing->blood) > 0.5f) texts.push_back("It is not healthy to wear this");
    return texts;
}

// Not each bit of dirt, because the whole world is sent when something changes.
static bool raise(float& value, float amount) {
    const int before = int(value * 10);
    value = std::clamp(value + amount, 0.0f, 1.0f);
    return int(value * 10) != before;
}

bool addBlood(entt::registry& registry, entt::entity item, float amount) { return raise(registry.get<Clothing>(item).blood, amount); }

bool wearClothes(entt::registry& registry, entt::entity player, const Situation& situation, float seconds) {
    const float usual = 1.0f / 180, sweating = 1.0f / 60; // per minute. A day has 60, so clean clothes are filthy after three of them
    const float perHealth = 0.04f; // blood on them for each health that he loses by bleeding
    const float minutes = seconds / 60;
    const bool sweats = situation.now[Situation::Running] > 0 || situation.now[Situation::Working] > 0 || situation.now[Situation::Fighting] > 0;
    const Health& health = registry.get<Health>(player);
    bool changed = false;
    for (entt::entity worn : registry.get<Carrier>(player).containers) {
        if (!registry.all_of<Clothing>(worn)) continue;
        changed |= raise(registry.get<Clothing>(worn).dirt, (usual + (sweats ? sweating : 0)) * minutes);
        for (const Wound& wound : health.wounds)
            if (isOver(registry, worn, wound.part)) changed |= addBlood(registry, worn, perHealth * bleeding(health, wound) * minutes);
    }
    return changed;
}

// --- Washing

entt::entity washingPlace(const entt::registry& registry, entt::entity player) {
    entt::entity closest = entt::null;
    float least = 0;
    for (int i = 0; i < buildingTypeCount(); ++i) {
        if (typeOf(BuildingId(i)).washes <= 0) continue;
        const entt::entity place = closestOf(registry, player, BuildingId(i));
        if (place == entt::null) continue;
        const float distance = glm::distance(registry.get<Transform>(place).position, registry.get<Transform>(player).position);
        if (closest != entt::null && distance >= least) continue;
        closest = place;
        least = distance;
    }
    return closest;
}

std::string washProblem(const entt::registry& registry, entt::entity player, entt::entity item) {
    if (!canReach(registry, player, item)) return "Too far away";
    const Clothing& clothing = registry.get<Clothing>(item);
    if (clothing.dirt <= 0 && clothing.blood <= 0) return "It is already clean";
    const entt::entity place = washingPlace(registry, player);
    return place != entt::null && isInReach(registry, player, place) ? "" : "You need water in reach, such as a well";
}

void wash(entt::registry& registry, entt::entity item) { registry.get<Clothing>(item) = {}; }
