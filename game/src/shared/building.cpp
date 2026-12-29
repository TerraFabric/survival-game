#include "building.h"
#include "zombies.h"
#include "components.h"
#include "placing.h"
#include "storeys.h"
#include <algorithm>
#include <engine/physics/near.h>
#include <limits>
#include <glm/gtc/constants.hpp>
#include <stdexcept>

// --- The types

static std::vector<BuildingType> types; // in the order of the file

// Around all boxes of the shape, unless the file says it.
static Collider readCollider(Entry& entry, const std::vector<Box>& shape) {
    Collider collider;
    if (entry.has("collider")) {
        const Json& size = entry.get("collider", Json::List);
        bool good = size.values.size() == 2;
        for (const Json& value : size.values) good &= value.kind == Json::Number && value.number > 0;
        if (!good) entry.fail("\"collider\" should have 2 numbers, its width and depth", size.line);
        collider.halfSize = glm::vec2(size.values[0].number, size.values[1].number) / 2.0f;
        return collider;
    }
    for (const Box& box : shape)
        collider.halfSize = glm::max(collider.halfSize, glm::abs(glm::vec2(box.center.x, box.center.z)) + glm::vec2(box.size.x, box.size.z) / 2.0f);
    return collider;
}

static Block readBlock(const Entry& entry, const Json& json) {
    Block block{};
    for (auto [name, vector] : {std::pair("at", &block.center), std::pair("size", &block.size)}) {
        const Json* list = json.find(name);
        bool good = list && list->kind == Json::List && list->values.size() == 3;
        for (int i = 0; good && i < 3; ++i) good = list->values[i].kind == Json::Number;
        if (!good) entry.fail(std::string("a block needs \"") + name + "\" with 3 numbers", json.line);
        for (int i = 0; i < 3; ++i) (*vector)[i] = float(list->values[i].number);
    }
    return block;
}

// What is in the way at each height. Usually one box, but a wall with a door has a hole.
static void readBlocks(Entry& entry, BuildingType& type) {
    float top = 0;
    for (const Box& box : type.shape) top = glm::max(top, box.center.y + box.size.y / 2);
    const glm::vec2 half = type.collider.halfSize;
    type.top = top;
    if (type.stairs) { // the steps. He walks up a slope, and each step has to be low enough to get on the next one
        const int steps = 10;
        for (int i = 0; i < steps; ++i) {
            const float high = storeyHeight * float(i + 1) / steps, deep = 2 * half.y / steps;
            type.blocks.push_back({{0, high / 2, half.y - deep * (float(i) + 0.5f)}, {2 * half.x, high, deep}});
        }
    } else if (entry.has("blocks")) {
        for (const Json& json : entry.get("blocks", Json::List).values) type.blocks.push_back(readBlock(entry, json));
    } else {
        type.blocks.push_back({{0, top / 2, 0}, {2 * half.x, top, 2 * half.y}});
    }
    type.closed = type.blocks;
    if (entry.has("door")) type.closed.push_back(*(type.door = readBlock(entry, entry.get("door", Json::Object))));
}

// From where to where it takes up room. Two things can be at the same place if one is above the other.
// A floor lies below what stands on it, and walls end just below the next floor. Nothing can be above stairs, or he would hit his head.
static glm::vec2 heightsOf(const BuildingType& type, float at) {
    if (type.floor) return {at - 0.2f, at};
    if (type.stairs) return {at, at + 2 * storeyHeight - 0.4f};
    return {type.overhead ? at - 0.2f : at, at + glm::min(type.top, storeyHeight - 0.2f)};
}

static BuildingType readType(Entry& entry) {
    BuildingType type;
    readWork(entry, "materials", type);
    type.shape = readShape(entry);
    type.collider = readCollider(entry, type.shape);
    if (entry.has("vaultable")) type.vaultable = entry.get("vaultable", Json::Bool).yes;
    type.jumpAccidents = readAccidents(entry, "jumpAccidents");
    type.bed = entry.yes("bed");
    type.floor = entry.yes("floor");
    type.stairs = entry.yes("stairs");
    type.holdsUp = entry.yes("holdsUp");
    type.overhead = entry.yes("overhead");
    type.fallAccidents = readAccidents(entry, "fallAccidents");
    readBlocks(entry, type);
    if (entry.has("opening")) type.opening = entry.text("opening");
    type.climbable = type.blocks;
    if (type.vaultable && !type.opening.empty()) std::erase_if(type.climbable, [](const Block& block) { return block.center.y + block.size.y / 2 < storeyHeight / 2; });
    if (entry.has("strength")) type.strength = entry.count("strength");
    if (entry.has("fits")) type.fits = entry.text("fits");
    if (entry.has("glassItem")) type.glassItem = findItem(entry.text("glassItem"));
    if (entry.has("glass")) type.glass = readBlock(entry, entry.get("glass", Json::Object));
    type.glassOpens = entry.yes("glassOpens");
    type.glassAccidents = readAccidents(entry, "glassAccidents");
    type.brokenAccidents = readAccidents(entry, "brokenAccidents");
    if (entry.has("light")) type.light = readLamp(entry.inside("light"));
    if (entry.has("holds")) readHolds(entry, type.holds, type.largestInside);
    if (entry.has("station")) type.station = entry.text("station");
    if (entry.has("washes")) type.washes = entry.number("washes");
    if (entry.has("sharpens")) type.sharpens = readSharpening(entry.inside("sharpens"));
    return type;
}

void loadBuildings() {
    types.clear();
    readDataFile("buildings.json", [](Entry& entry) { types.push_back(readType(entry)); });
    for (const BuildingType& type : types)
        if (type.light) checkLamp(*type.light);
}

int buildingTypeCount() { return int(types.size()); }
const BuildingType& typeOf(BuildingId id) { return types[int(id)]; }

const Block* paneOf(const BuildingType& type) { return type.door ? &*type.door : type.glass ? &*type.glass : nullptr; }

BuildingId findBuilding(const std::string& id) {
    for (int i = 0; i < buildingTypeCount(); ++i)
        if (types[i].id == id) return BuildingId(i);
    throw std::runtime_error("There is no building \"" + id + "\" in buildings.json");
}

// --- Questions

std::string stationName(const std::string& station) {
    for (const BuildingType& type : types)
        if (type.station == station) return type.name;
    return "";
}

bool stationInReach(const entt::registry& registry, entt::entity player, const std::string& station) {
    for (auto [entity, transform, building] : registry.view<const Transform, const Building>().each())
        if (typeOf(building.id).station == station && isInReach(registry, player, entity)) return true;
    return false;
}

Transform placeOnGrid(BuildingId id, glm::vec2 position, int turns, int storey) {
    if (typeOf(id).overhead) ++storey;
    if (typeOf(id).fits.empty()) position = glm::round(position / buildGrid) * buildGrid; // or snapToOpening would start from the wrong place
    return {{position.x, storeyHeight * float(storey), position.y}, {0, glm::half_pi<float>() * float(turns), 0}};
}

Transform snapToOpening(const entt::registry& registry, BuildingId id, const Transform& place) {
    const BuildingType& type = typeOf(id);
    Transform snapped = place;
    float closest = 1.2f; // units
    if (type.fits.empty()) return place;
    for (entt::entity entity : thingsNear(registry, place.position, closest)) {
        const Building* wall = registry.try_get<Building>(entity);
        if (!wall || typeOf(wall->id).opening != type.fits) continue;
        const Transform& there = registry.get<Transform>(entity);
        const float far = glm::length(glm::vec2(there.position.x - place.position.x, there.position.z - place.position.z));
        if (far >= closest || glm::abs(there.position.y - place.position.y) > 0.1f) continue;
        closest = far;
        snapped = there;
        if (glm::cos(there.angles.y - place.angles.y) < -0.01f) snapped.angles.y += glm::pi<float>(); // he chooses to which side it opens
    }
    return snapped;
}

entt::entity wallAround(const entt::registry& registry, BuildingId id, const Transform& place) {
    for (entt::entity entity : thingsNear(registry, place.position, 0)) {
        const Building* wall = registry.try_get<Building>(entity);
        if (!wall || typeOf(id).fits.empty() || typeOf(wall->id).opening != typeOf(id).fits) continue;
        const Transform& there = registry.get<Transform>(entity);
        if (glm::distance(there.position, place.position) < 0.1f && glm::abs(glm::cos(there.angles.y - place.angles.y)) > 0.99f) return entity;
    }
    return entt::null;
}

entt::entity thingInOpening(const entt::registry& registry, entt::entity wall) {
    const Transform& place = registry.get<Transform>(wall);
    for (entt::entity entity : thingsNear(registry, place.position, 0))
        if (const Building* building = registry.try_get<Building>(entity); building && wallAround(registry, building->id, registry.get<Transform>(entity)) == wall) return entity;
    return entt::null;
}

std::string placeProblem(const entt::registry& registry, BuildingId id, const Transform& place) {
    Collider shape = typeOf(id).collider;

    // All of it has to be on the map. Turned, a box reaches differently far to the side and to the back.
    float c = glm::abs(glm::cos(place.angles.y)), s = glm::abs(glm::sin(place.angles.y));
    glm::vec2 half = shape.halfSize, reach(c * half.x + s * half.y, s * half.x + c * half.y);
    if (glm::abs(place.position.x) + reach.x > mapSize / 2 || glm::abs(place.position.z) + reach.y > mapSize / 2) return "Outside of the map";

    shape.halfSize = glm::max(shape.halfSize - 0.15f, 0.0f); // a bit smaller, so two fences can share a corner
    const glm::vec2 own = heightsOf(typeOf(id), place.position.y);
    for (entt::entity entity : thingsNear(registry, place.position, reach.x + reach.y)) {
        const Transform& transform = registry.get<Transform>(entity);
        const Building* building = registry.try_get<Building>(entity);
        const Blueprint* blueprint = registry.try_get<Blueprint>(entity);
        const std::string fits = building || blueprint ? typeOf(building ? building->id : blueprint->id).fits : "";
        if (!typeOf(id).fits.empty()) { // its wall is around it, so only another one is in the way
            if (fits == typeOf(id).fits && glm::distance(transform.position, place.position) < 0.1f) return "There is one in it already";
            continue;
        }
        if (!fits.empty()) continue; // its wall counts
        if (building || blueprint) { // trees and the like take up all heights
            const glm::vec2 other = heightsOf(typeOf(building ? building->id : blueprint->id), transform.position.y);
            if (own.x >= other.y || other.x >= own.y) continue;
        }
        Collider otherShape = registry.get<Collider>(entity);
        otherShape.halfSize = glm::max(otherShape.halfSize - 0.05f, 0.0f); // for rounding
        if (overlap(place, shape, transform, otherShape)) return "Something is in the way";
    }
    return supportProblem(registry, id, place);
}

bool isComplete(const Blueprint& blueprint) {
    const std::vector<Work::Part>& materials = typeOf(blueprint.id).materials;
    for (size_t i = 0; i < materials.size(); ++i)
        if (blueprint.delivered[i] < materials[i].count) return false;
    return true;
}

bool isSomeoneInside(const entt::registry& registry, entt::entity blueprint) {
    const Transform& place = registry.get<Transform>(blueprint);
    const BuildingType& type = typeOf(registry.get<Blueprint>(blueprint).id);
    if (type.floor || type.overhead) return false; // below his feet or above his head
    const Collider& shape = registry.get<Collider>(blueprint);
    for (auto [entity, transform, collider, player] : registry.view<const Transform, const Collider, const Player>().each())
        if (glm::abs(transform.position.y - place.position.y) < storeyHeight / 2 && overlap(transform, collider, place, shape)) return true;
    return false;
}

std::optional<size_t> nextMaterial(const entt::registry& registry, const std::vector<entt::entity>& usable, entt::entity entity, int only) {
    const Blueprint& blueprint = registry.get<Blueprint>(entity);
    const std::vector<Work::Part>& materials = typeOf(blueprint.id).materials;
    for (size_t i = 0; i < materials.size(); ++i)
        if ((only < 0 || int(i) == only) && blueprint.delivered[i] < materials[i].count && countOf(registry, usable, materials[i].item) > 0) return i;
    return {};
}

std::string deliverProblem(const entt::registry& registry, entt::entity player, const std::vector<entt::entity>& usable, entt::entity entity, int only) {
    if (!isInReach(registry, player, entity)) return "Too far away";
    if (isComplete(registry.get<Blueprint>(entity))) return "It already has all materials";
    const Blueprint& blueprint = registry.get<Blueprint>(entity);
    if (only >= 0 && blueprint.delivered[only] >= typeOf(blueprint.id).materials[only].count) return "It already has enough of this";
    if (!nextMaterial(registry, usable, entity, only)) return only >= 0 ? "There is none of this in reach" : "There are no materials for it in reach";
    return "";
}

std::string buildProblem(const entt::registry& registry, entt::entity player, const std::vector<entt::entity>& usable, entt::entity entity) {
    const Blueprint& blueprint = registry.get<Blueprint>(entity);
    const BuildingType& type = typeOf(blueprint.id);
    if (!isInReach(registry, player, entity)) return "Too far away";
    if (!isComplete(blueprint)) return "Materials are missing";
    if (std::string problem = supportProblem(registry, blueprint.id, registry.get<Transform>(entity)); !problem.empty()) return problem;
    if (!hasTools(registry, usable, type)) return "A tool is missing";
    if (!hasLevel(registry, player, type)) return "Your skill is too low";
    return "";
}

std::string takeApartProblem(const entt::registry& registry, entt::entity player, const std::vector<entt::entity>& usable, entt::entity entity) {
    const Container* container = registry.try_get<Container>(entity);
    if (!isInReach(registry, player, entity)) return "Too far away";
    if (container && !container->items.empty()) return "Empty it first";
    if (holdsSomethingUp(registry, entity)) return "It holds something up";
    for (auto [player, component, transform] : registry.view<const Player, const Transform>().each())
        if (!component.dead && transform.position.y > 1 && groundUnder(registry, transform.position).on == entity) return "Someone stands on it";
    if (!hasTools(registry, usable, typeOf(registry.get<Building>(entity).id))) return "A tool is missing";
    return "";
}

bool canOpen(const entt::registry& registry, entt::entity thing) {
    if (registry.all_of<Door>(thing)) return true;
    const Glass* glass = registry.try_get<Glass>(thing);
    return glass && !glass->broken && typeOf(registry.get<Building>(thing).id).glassOpens;
}

bool isOpen(const entt::registry& registry, entt::entity thing) {
    const Door* door = registry.try_get<Door>(thing);
    const Glass* glass = registry.try_get<Glass>(thing);
    return (door && door->open) || (glass && glass->open);
}

std::string openProblem(const entt::registry& registry, entt::entity player, entt::entity thing) {
    return isInReach(registry, player, thing) ? "" : "Too far away";
}

entt::entity closedAt(const entt::registry& registry, glm::vec3 place) {
    for (entt::entity entity : thingsNear(registry, place, 0)) {
        const Door* door = registry.try_get<Door>(entity);
        const Glass* glass = registry.try_get<Glass>(entity);
        if (!(door && !door->open) && !(glass && glass->isInTheWay())) continue;
        const Transform& there = registry.get<Transform>(entity);
        if (glm::abs(there.position.y - place.y) < 1 && distanceTo(place, there, registry.get<Collider>(entity)) <= 0) return entity;
    }
    return entt::null;
}

bool isWeak(const entt::registry& registry, entt::entity thing) {
    const Strength* strength = registry.try_get<Strength>(thing);
    const Glass* glass = registry.try_get<Glass>(thing);
    return strength && !(glass && glass->broken) && 2 * strength->left <= typeOf(registry.get<Building>(thing).id).strength;
}

bool isSomeoneInOpening(const entt::registry& registry, entt::entity thing) {
    const Block& leaf = *paneOf(typeOf(registry.get<Building>(thing).id));
    const Transform& place = registry.get<Transform>(thing);
    auto isInIt = [&](const Transform& transform, const Collider& collider) {
        return glm::abs(transform.position.y - place.position.y) < storeyHeight / 2 && overlap(transform, collider, place, Collider{.halfSize = {leaf.size.x / 2, leaf.size.z / 2}});
    };
    for (auto [player, component, collider, transform] : registry.view<const Player, const Collider, const Transform>().each())
        if (!component.dead && isInIt(transform, collider)) return true;
    for (auto [zombie, component, collider, transform] : registry.view<const Zombie, const Collider, const Transform>(entt::exclude<Corpse>).each())
        if (isInIt(transform, collider)) return true;
    return false;
}

float takeApartSeconds(const BuildingType& type) { return type.seconds / 2; }

std::vector<Work::Part> partsBack(const entt::registry& registry, entt::entity building) {
    const BuildingType& type = typeOf(registry.get<Building>(building).id);
    const Glass* glass = registry.try_get<Glass>(building);
    std::vector<Work::Part> back;
    for (const Work::Part& part : type.materials)
        if (part.count / 2 > 0 && !(glass && glass->broken && part.item == type.glassItem)) back.push_back({part.item, part.count / 2});
    return back;
}

// --- Actions

void setBlocks(entt::registry& registry, entt::entity entity) {
    const BuildingType& type = typeOf(registry.get<Building>(entity).id);
    const Door* door = registry.try_get<Door>(entity);
    registry.emplace_or_replace<Blocks>(entity, door && !door->open ? &type.closed : &type.blocks);
}

void setOpen(entt::registry& registry, entt::entity thing, bool open) {
    if (Door* door = registry.try_get<Door>(thing)) door->open = open;
    else registry.get<Glass>(thing).open = open;
    setBlocks(registry, thing);
}

// Gives it everything that a finished building of its type has.
static void makeReal(entt::registry& registry, entt::entity entity, BuildingId id) {
    const BuildingType& type = typeOf(id);
    registry.emplace<Building>(entity, id);
    registry.emplace_or_replace<Collider>(entity, type.collider);
    if (type.vaultable) registry.emplace<Vaultable>(entity);
    if (type.door) registry.emplace<Door>(entity);
    if (type.glass) registry.emplace<Glass>(entity);
    if (type.strength > 0) registry.emplace<Strength>(entity, type.strength);
    setBlocks(registry, entity);
    if (type.light) registry.emplace<Lamp>(entity, newLamp(*type.light));
    if (type.holds > 0) registry.emplace<Container>(entity, type.name, type.holds, type.largestInside);
}

entt::entity addBuilding(entt::registry& registry, BuildingId id, glm::vec3 position, float angle) {
    entt::entity entity = registry.create();
    registry.emplace<Transform>(entity, position, glm::vec3(0, angle, 0));
    makeReal(registry, entity, id);
    return entity;
}

entt::entity addBlueprint(entt::registry& registry, BuildingId id, const Transform& place, int builder) {
    entt::entity entity = registry.create();
    registry.emplace<Transform>(entity, place);
    registry.emplace<Blueprint>(entity, id, std::vector<int>(typeOf(id).materials.size()), builder);
    Collider collider = typeOf(id).collider;
    collider.solid = false;
    registry.emplace<Collider>(entity, collider);
    return entity;
}

void deliver(entt::registry& registry, entt::entity player, entt::entity entity, int only) {
    std::optional<size_t> next = nextMaterial(registry, usableItems(registry, player), entity, only);
    if (!next) return;
    std::vector<entt::entity> carried = usableItems(registry, player);
    std::erase_if(carried, [&](entt::entity item) { return !isCarried(registry, player, item); });
    Blueprint& blueprint = registry.get<Blueprint>(entity);
    const Work::Part& part = typeOf(blueprint.id).materials[*next];
    blueprint.delivered[*next] += useUp(registry, carried, part.item, part.count - blueprint.delivered[*next]);
}

void finish(entt::registry& registry, entt::entity entity) {
    BuildingId id = registry.get<Blueprint>(entity).id;
    registry.remove<Blueprint>(entity);
    makeReal(registry, entity, id);
}

static void dropSome(entt::registry& registry, entt::entity player, ItemId item, int count) {
    if (count == 0) return;
    for (entt::entity entity : addItems(registry, item, count)) drop(registry, player, entity);
}

void cancel(entt::registry& registry, entt::entity player, entt::entity entity) {
    Blueprint blueprint = registry.get<Blueprint>(entity);
    registry.destroy(entity);
    const std::vector<Work::Part>& materials = typeOf(blueprint.id).materials;
    for (size_t i = 0; i < materials.size(); ++i) dropSome(registry, player, materials[i].item, blueprint.delivered[i]);
}

void takeApart(entt::registry& registry, entt::entity player, entt::entity entity) {
    const std::vector<Work::Part> back = partsBack(registry, entity);
    registry.destroy(entity);
    letItemsFall(registry); // what stood on it
    for (const Work::Part& part : back) dropSome(registry, player, part.item, part.count);
}
