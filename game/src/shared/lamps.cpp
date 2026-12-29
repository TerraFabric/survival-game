#include "lamps.h"
#include "building.h"
#include "day.h"
#include "items.h"
#include "work.h"
#include <algorithm>
#include <engine/scene/components.h>
#include <format>
#include <optional>

// --- Reading the files

static glm::vec3 readVector(Entry& entry, const std::string& name) {
    const Json& list = entry.get(name, Json::List);
    bool good = list.values.size() == 3;
    for (const Json& value : list.values) good &= value.kind == Json::Number;
    if (!good) entry.fail("\"" + name + "\" needs 3 numbers", list.line);
    return {list.values[0].number, list.values[1].number, list.values[2].number};
}

LampType readLamp(Entry entry) {
    LampType type;
    type.color = readVector(entry, "color");
    type.radius = entry.number("radius");
    type.at = readVector(entry, "at");
    if (entry.has("minutes")) type.minutes = entry.number("minutes");
    if (entry.has("fuel")) {
        if (type.minutes == 0) entry.fail("something with \"fuel\" also needs \"minutes\"");
        const Json& fuels = entry.get("fuel", Json::Object);
        for (size_t i = 0; i < fuels.names.size(); ++i) {
            const Json& minutes = fuels.values[i];
            if (minutes.kind != Json::Number || minutes.number <= 0) entry.fail("each \"fuel\" needs the minutes that it burns", minutes.line);
            type.fuels.push_back({fuels.names[i], float(minutes.number)});
        }
    }
    if (entry.has("leaves")) type.leaves = entry.text("leaves");
    if (entry.has("fire")) type.fire = entry.number("fire");
    type.hangs = entry.yes("hangs");
    type.atNight = entry.yes("atNight");
    if (type.atNight && type.minutes > 0) entry.fail("something with \"atNight\" can't have \"minutes\"");
    entry.checkNames();
    return type;
}

void checkLamp(const LampType& type) {
    for (const LampType::Fuel& fuel : type.fuels) findItem(fuel.item);
    if (!type.leaves.empty()) findItem(type.leaves);
}

Lamp newLamp(const LampType& type) { return {type.minutes * 60, type.minutes == 0 && !type.atNight}; }

// --- Questions

const LampType* lampTypeOf(const entt::registry& registry, entt::entity thing) {
    const Item* item = registry.try_get<Item>(thing);
    const Building* building = registry.try_get<Building>(thing);
    const std::optional<LampType>* type = item ? &item->type().light : building ? &typeOf(building->id).light : nullptr;
    return type && *type ? &**type : nullptr;
}

std::string lampText(const entt::registry& registry, entt::entity thing) {
    const LampType* type = lampTypeOf(registry, thing);
    const Lamp* lamp = registry.try_get<Lamp>(thing);
    if (!type || !lamp || type->minutes == 0) return "";
    if (lamp->left <= 0) return "It needs fuel";
    const int minutes = int(glm::ceil(lamp->left / 60));
    return std::format("{}, {} {} left", lamp->on ? "Burns" : "Not lit", minutes, minutes == 1 ? "minute" : "minutes");
}

static const std::string lightingFires = "lighting fires"; // the use of an item, such as matches

// An open fire that already burns, such as a campfire, or the torch in his hand.
static bool hasFlame(const entt::registry& registry, entt::entity player) {
    const std::vector<Burning> burning = burningLamps(registry);
    return std::any_of(burning.begin(), burning.end(), [&](const Burning& one) { return lampTypeOf(registry, one.lamp)->fire > 0 && canReach(registry, player, one.lamp); });
}

std::string lightProblem(const entt::registry& registry, entt::entity player, const std::vector<entt::entity>& usable, entt::entity entity, bool on) {
    const Lamp& lamp = registry.get<Lamp>(entity);
    if (!canReach(registry, player, entity)) return "Too far away";
    if (lampTypeOf(registry, entity)->minutes == 0) return "It always burns";
    if (lamp.on == on) return on ? "It already burns" : "It doesn't burn";
    if (!on) return "";
    if (lamp.left <= 0) return "It needs fuel";
    return hasTool(registry, usable, lightingFires) || hasFlame(registry, player) ? "" : "You need a flame, or something for " + lightingFires;
}

std::string fuelProblem(const entt::registry& registry, entt::entity player, const std::vector<entt::entity>& usable, entt::entity entity, int fuel) {
    const LampType& type = *lampTypeOf(registry, entity);
    if (!canReach(registry, player, entity)) return "Too far away";
    if (registry.get<Lamp>(entity).left > 0.9f * type.minutes * 60) return "It is full";
    return countOf(registry, usable, findItem(type.fuels[fuel].item)) > 0 ? "" : "There is none of this in reach";
}

std::vector<Burning> burningLamps(const entt::registry& registry) {
    std::vector<Burning> burning;
    auto isOn = [&](entt::entity entity) {
        const Lamp* lamp = registry.try_get<Lamp>(entity);
        return lamp && lamp->on && lampTypeOf(registry, entity);
    };
    for (auto [entity, lamp, transform] : registry.view<const Lamp, const Transform>().each()) {
        if (!isOn(entity)) continue;
        const glm::vec3 at = lampTypeOf(registry, entity)->at;
        const float c = glm::cos(transform.angles.y), s = glm::sin(transform.angles.y);
        burning.push_back({entity, entt::null, transform.position + glm::vec3(c * at.x + s * at.z, at.y, -s * at.x + c * at.z)});
    }
    for (auto [player, carrier, transform] : registry.view<const Carrier, const Transform>().each())
        for (entt::entity container : carrier.containers) {
            const Container* hands = registry.try_get<Container>(container);
            if (!hands || !hands->hands) continue;
            for (entt::entity item : hands->items)
                if (isOn(item)) burning.push_back({item, player, transform.position + glm::vec3(0, 1.2f, 0)});
        }
    return burning;
}

float lightAt(const entt::registry& registry, glm::vec3 position) {
    float most = 0;
    for (const Burning& burning : burningLamps(registry)) {
        const float far = glm::distance(position, burning.position) / lampTypeOf(registry, burning.lamp)->radius; // 1 where the light ends
        most = std::max(most, glm::clamp(2 - 2 * far, 0.0f, 1.0f)); // the inner half is bright
    }
    return most;
}

// --- Actions

void setLight(entt::registry& registry, entt::entity player, entt::entity lamp, bool on) {
    if (on && !hasFlame(registry, player))
        if (const entt::entity match = bestTool(registry, usableItems(registry, player), lightingFires); match != entt::null) removeSome(registry, match, 1);
    registry.get<Lamp>(lamp).on = on;
}

void addFuel(entt::registry& registry, entt::entity player, entt::entity entity, int number) {
    const LampType& type = *lampTypeOf(registry, entity);
    const LampType::Fuel& fuel = type.fuels[number];
    if (useUp(registry, usableItems(registry, player), findItem(fuel.item), 1) == 0) return;
    Lamp& lamp = registry.get<Lamp>(entity);
    lamp.left = std::min(lamp.left + fuel.minutes * 60, type.minutes * 60);
    if (!type.leaves.empty()) store(registry, player, addItem(registry, findItem(type.leaves), 1));
}

void switchLamps(entt::registry& registry, float hour) {
    const bool night = darkness(hour) > 0.5f;
    for (auto [entity, lamp] : registry.view<Lamp>().each())
        if (const LampType* type = lampTypeOf(registry, entity); type && type->atNight) lamp.on = night;
}

bool burnLamps(entt::registry& registry, float seconds) {
    std::vector<entt::entity> open; // the ones that get air. In a bag or a crate it goes out
    for (const Burning& burning : burningLamps(registry)) open.push_back(burning.lamp);
    bool changed = false;
    std::vector<entt::entity> gone;
    for (auto [entity, lamp] : registry.view<Lamp>().each()) {
        const LampType* type = lampTypeOf(registry, entity);
        if (!lamp.on || !type || type->minutes == 0) continue;
        lamp.left = std::max(lamp.left - seconds, 0.0f);
        lamp.on = lamp.left > 0 && std::find(open.begin(), open.end(), entity) != open.end();
        changed |= !lamp.on;
        if (lamp.left <= 0 && type->fuels.empty() && registry.all_of<Item>(entity)) gone.push_back(entity);
    }
    for (entt::entity item : gone) removeSome(registry, item, 1);
    return changed;
}
