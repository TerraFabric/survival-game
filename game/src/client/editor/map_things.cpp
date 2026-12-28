#include "map_things.h"
#include "client/world/cutaway.h"
#include "server/map.h"
#include "server/saved_world.h"
#include "server/zombies.h"
#include "shared/building.h"
#include "shared/day.h"
#include "shared/items.h"
#include "shared/placing.h"
#include "shared/storeys.h"
#include <engine/animation/animator.h>
#include <engine/physics/collider.h>
#include <glm/gtc/constants.hpp>
#include <vector>

static const char* const propTexts[] = {"Windmill", "Stump", "Dark bush"}; // in the order of Prop::Kind

int typesOf(MapThing::Kind kind) {
    switch (kind) {
    case MapThing::OfBuilding: return buildingTypeCount();
    case MapThing::OfItem: return itemTypeCount();
    case MapThing::OfTree: return treeTypeCount();
    case MapThing::OfPlant: return plantTypeCount();
    case MapThing::OfZombie: return zombieTypeCount();
    default: return int(std::size(propTexts));
    }
}

std::string nameOf(MapThing thing) {
    switch (thing.kind) {
    case MapThing::OfBuilding: return typeOf(BuildingId(thing.type)).name;
    case MapThing::OfItem: return typeOf(ItemId(thing.type)).name;
    case MapThing::OfTree: return typeOf(TreeId(thing.type)).name;
    case MapThing::OfPlant: return typeOf(PlantId(thing.type)).name;
    case MapThing::OfZombie: return typeOf(ZombieId(thing.type)).name;
    default: return propTexts[thing.type];
    }
}

std::optional<MapThing> thingOf(const entt::registry& registry, entt::entity entity) {
    if (!registry.valid(entity) || !registry.all_of<Transform>(entity)) return {};
    if (const Building* building = registry.try_get<Building>(entity)) return MapThing{MapThing::OfBuilding, int(building->id)};
    if (const Item* item = registry.try_get<Item>(entity)) return MapThing{MapThing::OfItem, int(item->id)};
    if (const Tree* tree = registry.try_get<Tree>(entity)) return MapThing{MapThing::OfTree, int(tree->id)};
    if (const Plant* plant = registry.try_get<Plant>(entity)) return MapThing{MapThing::OfPlant, int(plant->id)};
    if (const Prop* prop = registry.try_get<Prop>(entity)) return MapThing{MapThing::OfProp, int(prop->kind)};
    if (const Zombie* zombie = registry.try_get<Zombie>(entity)) return MapThing{MapThing::OfZombie, int(zombie->id)};
    return {};
}

Transform placeOf(const entt::registry& registry, MapThing thing, const Transform& wanted, bool onGrid) {
    Transform place = wanted;
    if (thing.kind == MapThing::OfItem) return place; // it lies where the mouse points, such as on a table
    if (thing.kind != MapThing::OfBuilding) {
        place.position.y = groundUnder(registry, place.position).height;
        return place;
    }
    const BuildingId id = BuildingId(thing.type);
    const int storey = int(glm::round(wanted.position.y / storeyHeight));
    if (onGrid) return placeOnGrid(id, {wanted.position.x, wanted.position.z}, int(glm::round(wanted.angles.y / glm::half_pi<float>())), storey);
    place.position.y = placeOnGrid(id, {0, 0}, 0, storey).position.y;
    return place;
}

std::string placeProblem(const entt::registry& registry, MapThing thing, const Transform& place, bool anywhere) {
    if (glm::max(glm::abs(place.position.x), glm::abs(place.position.z)) > mapSize / 2) return "Outside of the map";
    if (anywhere) return "";
    if (thing.kind == MapThing::OfBuilding) return placeProblem(registry, BuildingId(thing.type), place);
    if (thing.kind == MapThing::OfItem) return placeItemProblem(registry, place.position);
    return "";
}

std::string moveProblem(entt::registry& registry, entt::entity entity, bool anywhere) {
    const std::optional<MapThing> thing = thingOf(registry, entity);
    const Collider* found = registry.try_get<Collider>(entity);
    if (!thing) return "";
    if (!found) return placeProblem(registry, *thing, registry.get<Transform>(entity), anywhere);
    const Collider own = *found;
    registry.remove<Collider>(entity); // for a moment, or it would be in its own way
    const std::string problem = placeProblem(registry, *thing, registry.get<Transform>(entity), anywhere);
    registry.emplace<Collider>(entity, own);
    return problem;
}

entt::entity addThing(entt::registry& registry, MapThing thing, const Transform& place, int count) {
    const float angle = place.angles.y;
    switch (thing.kind) {
    case MapThing::OfBuilding: return addBuilding(registry, BuildingId(thing.type), place.position, angle);
    case MapThing::OfTree: return addTree(registry, TreeId(thing.type), place.position, angle);
    case MapThing::OfPlant: return addPlant(registry, PlantId(thing.type), place.position, angle);
    case MapThing::OfProp: return addProp(registry, Prop::Kind(thing.type), place.position, angle);
    case MapThing::OfZombie: return addZombie(registry, ZombieId(thing.type), place);
    default: break;
    }
    const ItemId id = ItemId(thing.type);
    const entt::entity item = addItem(registry, id, typeOf(id).stacks() ? count : 1); // the others are all different, so each needs its own place
    putOnGround(registry, item, place.position, angle);
    return item;
}

static void destroyWithContents(entt::registry& registry, entt::entity entity) {
    std::vector<entt::entity> inside; // a copy, because the container goes too
    if (const Container* container = registry.try_get<Container>(entity)) inside = container->items;
    if (const Belongings* belongings = registry.try_get<Belongings>(entity)) inside.insert(inside.end(), belongings->items.begin(), belongings->items.end());
    registry.destroy(entity);
    for (entt::entity item : inside)
        if (registry.valid(item)) destroyWithContents(registry, item);
}

void removeThing(entt::registry& registry, entt::entity entity) {
    for (auto [other, container] : registry.view<Container>().each()) std::erase(container.items, entity); // if it is in one
    destroyWithContents(registry, entity);
    letItemsFall(registry);
}

std::string putInContainer(entt::registry& registry, entt::entity container, int itemType, int count) {
    const ItemId id = ItemId(itemType);
    const Container& room = registry.get<Container>(container);
    if (typeOf(id).size > room.largest) return "That is too large for it";
    if (weightInside(registry, container) + typeOf(id).weight * float(count) > room.maxWeight + 0.001f) return "That is too heavy for it"; // a bit extra, for rounding
    for (entt::entity there : room.items)
        if (Item& item = registry.get<Item>(there); item.id == id && typeOf(id).stacks()) {
            item.count += count;
            return "";
        }
    const std::vector<entt::entity> items = addItems(registry, id, count); // can move the containers in memory
    std::vector<entt::entity>& list = registry.get<Container>(container).items;
    list.insert(list.end(), items.begin(), items.end());
    return "";
}

std::string writeMap(const entt::registry& registry) { return writeWorldFile(registry, firstMorning, {}); }

void clearMap(entt::registry& registry) {
    std::vector<entt::entity> all;
    for (entt::entity entity : registry.view<entt::entity>())
        if (registry.any_of<Building, Blueprint, Item, Tree, Plant, Prop, Zombie, Corpse, PartOf>(entity)) all.push_back(entity);
    registry.destroy(all.begin(), all.end());
}

void readMap(entt::registry& registry, const std::string& text) {
    clearMap(registry);
    double days = 0; // only for saved worlds, as are the people
    People people;
    readWorldFile(text, registry, days, people);
}

void showStorey(entt::registry& registry, int storey, bool hideAbove, bool lowWalls) {
    const float everything = 1000, nothing = -1000;
    const float cut = 0.5f; // what is left of a wall
    const float floor = storeyHeight * float(storey), above = floor + 1.5f; // what begins higher is on the next storey
    auto isHidden = [&](glm::vec3 position) { return hideAbove && position.y > above; };
    for (auto [entity, model, transform] : registry.view<Model, const Transform>().each()) {
        const Building* building = registry.try_get<Building>(entity);
        const bool isLow = lowWalls && building && typeOf(building->id).holdsUp && glm::abs(transform.position.y - floor) < 0.1f;
        model.visibleTo = isHidden(transform.position) ? nothing : isLow ? floor + cut : everything;
        if (building) model.castsShadow = model.visibleTo == everything; // or it would be dark in a room without its roof
    }
    for (auto [entity, animator, transform] : registry.view<Animator, const Transform>().each()) animator.hidden = isHidden(transform.position);
    updateParts(registry);
}
