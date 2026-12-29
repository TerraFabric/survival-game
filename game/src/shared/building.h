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
    // For houses. See storeys.h
    bool floor = false;    // flat, and players stand on it
    bool stairs = false;   // up to the next storey, from its front to its back
    bool holdsUp = false;  // floors and roofs can lie on it
    bool overhead = false; // goes on top of the walls, one storey above who builds it
    std::optional<Block> door; // the part that opens, when it is closed. It turns around its left side
    std::string opening; // the kind of hole in this wall that something else goes into, such as a window. Empty if there is none
    std::string fits;    // goes only into a wall with this kind of opening
    std::optional<Block> glass; // Nobody can hit or grab through it until it breaks
    std::optional<ItemId> glassItem; // the material that is lost when it breaks
    bool glassOpens = false; // like a door: it turns around its left side
    std::vector<Accident> glassAccidents; // for who breaks it with his hands or his body
    std::vector<Accident> brokenAccidents; // for who jumps through what is left of it
    std::vector<Accident> fallAccidents; // for who falls off it, one storey deep
    std::vector<Block> blocks, closed;   // what is in the way, and the same with a closed door
    std::vector<Block> climbable;        // the same without what is below its opening, for who climbs through it
    int strength = 0; // how often zombies have to knock on its door or glass until it breaks. 0 if they never can
    float top = 0; // the height of its shape

    bool bed = false;    // someone can sleep in it, with his head at its -z end
    std::string station; // recipes ask for this name, so two buildings can be the same station
    std::optional<Sharpening> sharpens; // if you can sharpen blades at it
    float washes = 0;    // seconds to wash a piece of clothing at it. 0 if you can't
};

// The place of a type in the list.
enum class BuildingId : int {};

void loadBuildings(); // after the items and skills. Throws if there is a mistake in the file
int buildingTypeCount();
const BuildingType& typeOf(BuildingId id);
const Block* paneOf(const BuildingType& type); // the door or the glass of a window, when it is closed. Null for everything else
BuildingId findBuilding(const std::string& id); // throws if there is no such type

// --- Components

// Something that is finished.
struct Building {
    BuildingId id;
};

// On a building with a door in it.
struct Door {
    bool open = false;
};

// On a building with glass in it.
struct Glass {
    bool broken = false; // for good
    bool open = false;   // never when it is broken
    bool isInTheWay() const { return !broken && !open; }
};

// On a door or window that zombies can break.
struct Strength {
    int left; // knocks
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
Transform placeOnGrid(BuildingId id, glm::vec2 position, int turns, int storey);
// For what fits into an opening: into the closest one, if there is one right here. Everything else stays where it is.
Transform snapToOpening(const entt::registry& registry, BuildingId id, const Transform& place);
entt::entity wallAround(const entt::registry& registry, BuildingId id, const Transform& place); // the wall with the opening that this is in, or null
entt::entity thingInOpening(const entt::registry& registry, entt::entity wall); // such as its window, or null
std::string placeProblem(const entt::registry& registry, BuildingId id, const Transform& place);
// Doors, and windows with glass that opens and isn't broken.
bool canOpen(const entt::registry& registry, entt::entity thing); // also when it is open already
bool isOpen(const entt::registry& registry, entt::entity thing);
std::string openProblem(const entt::registry& registry, entt::entity player, entt::entity thing); // the same for closing it
entt::entity closedAt(const entt::registry& registry, glm::vec3 place); // the closed door or whole glass at this place, or null
bool isWeak(const entt::registry& registry, entt::entity thing); // a door or window that zombies have half broken
bool isSomeoneInOpening(const entt::registry& registry, entt::entity thing); // then it can't close
bool isComplete(const Blueprint& blueprint); // has all materials
// Which material he can add next: its place in the type's list. Nothing if all are there, or none is in reach.
// Only: one of its materials, by its place in the list. -1 is all of them.
std::optional<size_t> nextMaterial(const entt::registry& registry, const std::vector<entt::entity>& usable, entt::entity blueprint, int only);
bool isSomeoneInside(const entt::registry& registry, entt::entity blueprint);
std::string deliverProblem(const entt::registry& registry, entt::entity player, const std::vector<entt::entity>& usable, entt::entity blueprint, int only);
std::string buildProblem(const entt::registry& registry, entt::entity player, const std::vector<entt::entity>& usable, entt::entity blueprint);
std::string takeApartProblem(const entt::registry& registry, entt::entity player, const std::vector<entt::entity>& usable, entt::entity building);
float takeApartSeconds(const BuildingType& type);
std::vector<Work::Part> partsBack(const entt::registry& registry, entt::entity building); // when someone takes it apart

// --- Actions. These don't ask if it is possible.

entt::entity addBuilding(entt::registry& registry, BuildingId id, glm::vec3 position, float angle = 0); // finished
entt::entity addBlueprint(entt::registry& registry, BuildingId id, const Transform& place, int builder);
void setBlocks(entt::registry& registry, entt::entity building); // after its Building or Door has changed
void setOpen(entt::registry& registry, entt::entity thing, bool open); // only if canOpen
void deliver(entt::registry& registry, entt::entity player, entt::entity blueprint, int only); // the next material, as far as he carries it
void finish(entt::registry& registry, entt::entity blueprint);
void cancel(entt::registry& registry, entt::entity player, entt::entity blueprint);      // drops what was delivered
void takeApart(entt::registry& registry, entt::entity player, entt::entity building);    // drops half of the materials
