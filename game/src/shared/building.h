#pragma once
#include "shape.h"
#include "work.h"
#include <engine/physics/collider.h>
#include <optional>
#include <engine/scene/components.h>

// Everything that can be built. The types come from assets/data/buildings.json, and the map uses them too.
// No code knows a particular building, only what it can do.

struct BuildingType : Work {
    std::vector<Box> shape;
    Collider collider; // the ground it takes up

    // What it can do. All of these are optional.
    bool vaultable = false;
    std::vector<Accident> jumpAccidents; // for who jumps over it
    float holds = 0; // kg. 0 if nothing can go inside
    Size largestInside = Size::Small;
    std::optional<LampType> light; // if it can burn or shine
    bool bed = false;    // someone can sleep in it, with his head at its -z end
    std::string station; // recipes ask for this name, so two buildings can be the same station
};

// The place of a type in the list.
enum class BuildingId : int {};

void loadBuildings(); // after the items and skills. Throws if there is a mistake in the file
int buildingTypeCount();
const BuildingType& typeOf(BuildingId id);
BuildingId findBuilding(const std::string& id); // throws if there is no such type

// --- Components

// Something that is finished.
struct Building {
    BuildingId id;
};

// The plan of a building. It has a Collider that blocks nobody, until it is built and becomes the real thing.
struct Blueprint {
    BuildingId id;
    std::vector<int> delivered; // how many of each material, in the order of the type's list
    int builder = 0;            // the number of the player who placed it, who can be away
};

// --- Questions. The ones about a problem return why it is not possible, or an empty text if it is.

std::string stationName(const std::string& station); // for the interface. Empty if no building is one
bool stationInReach(const entt::registry& registry, entt::entity player, const std::string& station);

const float buildGrid = 1; // units. Buildings are placed on whole steps of it, and turned by quarters
Transform placeOnGrid(glm::vec2 position, int turns);
std::string placeProblem(const entt::registry& registry, BuildingId id, const Transform& place);
bool isComplete(const Blueprint& blueprint); // has all materials
// Which material he can add next: its place in the type's list. Nothing if all are there, or none is in reach.
// Only: one of its materials, by its place in the list. -1 is all of them.
std::optional<size_t> nextMaterial(const entt::registry& registry, const std::vector<entt::entity>& usable, entt::entity blueprint, int only);
bool isSomeoneInside(const entt::registry& registry, entt::entity blueprint);
std::string deliverProblem(const entt::registry& registry, entt::entity player, const std::vector<entt::entity>& usable, entt::entity blueprint, int only);
std::string buildProblem(const entt::registry& registry, entt::entity player, const std::vector<entt::entity>& usable, entt::entity blueprint);
std::string takeApartProblem(const entt::registry& registry, entt::entity player, const std::vector<entt::entity>& usable, entt::entity building);
float takeApartSeconds(const BuildingType& type);

// --- Actions. These don't ask if it is possible.

entt::entity addBuilding(entt::registry& registry, BuildingId id, glm::vec3 position, float angle = 0); // finished
entt::entity addBlueprint(entt::registry& registry, BuildingId id, const Transform& place, int builder);
void deliver(entt::registry& registry, entt::entity player, entt::entity blueprint, int only); // the next material, as far as he carries it
void finish(entt::registry& registry, entt::entity blueprint);
void cancel(entt::registry& registry, entt::entity player, entt::entity blueprint);      // drops what was delivered
void takeApart(entt::registry& registry, entt::entity player, entt::entity building);    // drops half of the materials
