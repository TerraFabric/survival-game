#include "building.h"
#include "components.h"
#include "placing.h"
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

static BuildingType readType(Entry& entry) {
    BuildingType type;
    readWork(entry, "materials", type);
    type.shape = readShape(entry);
    type.collider = readCollider(entry, type.shape);
    if (entry.has("vaultable")) type.vaultable = entry.get("vaultable", Json::Bool).yes;
    type.jumpAccidents = readAccidents(entry, "jumpAccidents");
    type.bed = entry.yes("bed");
    if (entry.has("light")) type.light = readLamp(entry.inside("light"));
    if (entry.has("holds")) readHolds(entry, type.holds, type.largestInside);
    if (entry.has("station")) type.station = entry.text("station");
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

Transform placeOnGrid(glm::vec2 position, int turns) {
    position = glm::round(position / buildGrid) * buildGrid;
    return {{position.x, 0, position.y}, {0, glm::half_pi<float>() * float(turns), 0}};
}

std::string placeProblem(const entt::registry& registry, BuildingId id, const Transform& place) {
    Collider shape = typeOf(id).collider;

    // All of it has to be on the map. Turned, a box reaches differently far to the side and to the back.
    float c = glm::abs(glm::cos(place.angles.y)), s = glm::abs(glm::sin(place.angles.y));
    glm::vec2 half = shape.halfSize, reach(c * half.x + s * half.y, s * half.x + c * half.y);
    if (glm::abs(place.position.x) + reach.x > mapSize / 2 || glm::abs(place.position.z) + reach.y > mapSize / 2) return "Outside of the map";

    shape.halfSize = glm::max(shape.halfSize - 0.15f, 0.0f); // a bit smaller, so two fences can share a corner
    for (auto [entity, transform, collider] : registry.view<const Transform, const Collider>().each())
        if (!collider.moves && overlap(place, shape, transform, collider)) return "Something is in the way";
    return "";
}

bool isComplete(const Blueprint& blueprint) {
    const std::vector<Work::Part>& materials = typeOf(blueprint.id).materials;
    for (size_t i = 0; i < materials.size(); ++i)
        if (blueprint.delivered[i] < materials[i].count) return false;
    return true;
}

bool isSomeoneInside(const entt::registry& registry, entt::entity blueprint) {
    const Transform& place = registry.get<Transform>(blueprint);
    const Collider& shape = registry.get<Collider>(blueprint);
    for (auto [entity, transform, collider, player] : registry.view<const Transform, const Collider, const Player>().each())
        if (overlap(transform, collider, place, shape)) return true;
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
    if (!hasTools(registry, usable, type)) return "A tool is missing";
    if (!hasLevel(registry, player, type)) return "Your skill is too low";
    return "";
}

std::string takeApartProblem(const entt::registry& registry, entt::entity player, const std::vector<entt::entity>& usable, entt::entity entity) {
    const Container* container = registry.try_get<Container>(entity);
    if (!isInReach(registry, player, entity)) return "Too far away";
    if (container && !container->items.empty()) return "Empty it first";
    if (!hasTools(registry, usable, typeOf(registry.get<Building>(entity).id))) return "A tool is missing";
    return "";
}

float takeApartSeconds(const BuildingType& type) { return type.seconds / 2; }

// --- Actions

// Gives it everything that a finished building of its type has.
static void makeReal(entt::registry& registry, entt::entity entity, BuildingId id) {
    const BuildingType& type = typeOf(id);
    registry.emplace<Building>(entity, id);
    registry.emplace_or_replace<Collider>(entity, type.collider);
    if (type.vaultable) registry.emplace<Vaultable>(entity);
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
    const BuildingType& type = typeOf(registry.get<Building>(entity).id);
    registry.destroy(entity);
    letItemsFall(registry); // what stood on it
    for (const Work::Part& part : type.materials) dropSome(registry, player, part.item, part.count / 2);
}
