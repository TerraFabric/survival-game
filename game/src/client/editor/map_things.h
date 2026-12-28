#pragma once
#include <engine/scene/components.h>
#include <entt/entt.hpp>
#include <optional>
#include <string>

// What the map editor can do with the world. There is no server here: it changes its own world, which only becomes the file of the map.

// Something that can be on the map: a kind, and the place of its type in the list of that kind.
struct MapThing {
    enum Kind { OfBuilding, OfItem, OfTree, OfPlant, OfProp, OfZombie };
    static const int kinds = 6;
    Kind kind;
    int type;
};

int typesOf(MapThing::Kind kind); // how many there are
std::string nameOf(MapThing thing);
std::optional<MapThing> thingOf(const entt::registry& registry, entt::entity entity); // nothing for the camera and the like

// The closest good place to this one. On the grid, a building goes to whole steps and quarter turns, and to the height of a storey.
Transform placeOf(const entt::registry& registry, MapThing thing, const Transform& wanted, bool onGrid);
// Why it can't be there, or an empty text. With anywhere, only the edge of the map counts.
std::string placeProblem(const entt::registry& registry, MapThing thing, const Transform& place, bool anywhere);
std::string moveProblem(entt::registry& registry, entt::entity entity, bool anywhere); // the same for one that is already there

entt::entity addThing(entt::registry& registry, MapThing thing, const Transform& place, int count); // count: of an item
void removeThing(entt::registry& registry, entt::entity entity); // with everything in it. What lay on it falls

std::string putInContainer(entt::registry& registry, entt::entity container, int itemType, int count); // returns why it doesn't fit, or an empty text

// The whole map as text, and back. Also to undo a change.
std::string writeMap(const entt::registry& registry);
void clearMap(entt::registry& registry); // only what is on the map
void readMap(entt::registry& registry, const std::string& text); // instead of what is there

// Hides what is above this storey, and cuts off its walls, to see what is inside.
void showStorey(entt::registry& registry, int storey, bool hideAbove, bool lowWalls);
