#pragma once

#include <vox/network/Replication.h>
#include <vox/scene/Scene.h>

#include <glm/glm.hpp>

#include <array>
#include <cstdint>
#include <vector>
#include <string>

class ServerWorld;
struct Item;
struct Reach;
struct Skills;
struct BuildingType;
struct RecipePart;

// What players build. It starts with a blueprint, which costs nothing and blocks nobody:
//
//     CLIENT                                       SERVER, BuildingServer.cpp
//     UpdateBuildMode, BuildModeClient.cpp:
//       a preview follows the mouse, and a
//       click places it
//       PlaceBlueprintMessage          ------->    PlaceBlueprint: may it be there?
//     PrepareBlueprints, BuildingClient.cpp:         a new entity with a Blueprint
//       how it looks                   <-------    the replication of the engine
//     the menu of a blueprint
//       CancelBlueprintMessage         ------->    CancelBlueprint: it is gone
//
// Snapping happens only in the game: the server gets a place, and doesn't care how the player found it.

inline constexpr float buildReach = 12;         // in units, how far from him a player can place and cancel
inline constexpr float shortestWall = 0.5f;     // in units, to fill a gap
inline constexpr float wallEndOverlap = 0.3f;   // so much of its end may be in another wall, or there would be no corners
inline constexpr float materialReach = 3;       // in units, so far from a blueprint materials can lie
inline constexpr float longWallCost = 1.1f;     // times the materials, for a wall that is longer because it is on a diagonal

// Where something is built
struct BuildPlace
{
    glm::vec2 position{0}; // of its middle, x and z in the world
    float angle = 0;       // around y, in radians
    float length = 0;      // at most GetLongestWall, or less to fill a gap
    void Fields(auto& fields) { fields(position, angle, length); }
};

// Component, on both sides. Its Transform says where it is
struct Blueprint
{
    static constexpr const char* name = "Blueprint";
    std::uint16_t type = 0; // see BuildingTypes::Find
    float length = 0;       // see BuildPlace
    void Fields(auto& fields) { fields(type, length); }
};

// Component, on both sides: what a blueprint becomes. It blocks the way
struct Building
{
    static constexpr const char* name = "Building";
    std::uint16_t type = 0;
    float length = 0;
    void Fields(auto& fields) { fields(type, length); }
};

// From the game to the server
struct PlaceBlueprintMessage
{
    static constexpr const char* name = "PlaceBlueprintMessage";
    std::uint16_t type = 0;
    BuildPlace place;
    void Fields(auto& fields) { fields(type, place); }
};

// From the game to the server. Anyone may cancel it
struct CancelBlueprintMessage
{
    static constexpr const char* name = "CancelBlueprintMessage";
    vox::NetworkId blueprint = 0;
    void Fields(auto& fields) { fields(blueprint); }
};

glm::vec2 GetWallDirection(float angle); // where its length points to, x and z in the world
// On a diagonal it is longer, so it reaches from one crossing of the grid to the next one there too.
// size: BuildingType::size.x. way: where it points to, 1 long
float GetLongestWall(float size, glm::vec2 way);
std::array<glm::vec2, 2> GetWallEnds(const BuildPlace& place);
BuildPlace GetBuildPlace(vox::Entity entity);

bool CanReachToBuild(vox::Entity player, glm::vec2 position);

// Why it can't be there, for the player. nullptr if it can. The game asks in every frame, and the server when he places it
const char* FindPlaceProblem(vox::Scene& scene, vox::Entity player, std::uint16_t type, const BuildPlace& place);

// The materials for a wall of this length. One that fills a gap needs as much as a whole one
std::vector<RecipePart> GetNeeds(const BuildingType& type, float length);

// What can we go into it: what the player has with him, and wha lies around the blueprint. Nothing is stored in a blueprint
std::vector<const Item*> FindMaterials(const Reach& reach, vox::Entity blueprint);

// The first thing that is missing to build it, such as "Carpentry 1" or "Plank x2". Empty if he can. The game asks before, and the server at the end
std::string FindMissingToBuild(const Reach& reach, const Skills& skills, vox::Entity blueprint);

void AddCollider(vox::Entity building, const BuildingType& type); // on both sides, or he would walk through it in his own game

void AddBuildingToServer(ServerWorld& world);
void AddBuildingToClient(vox::Scene& scene); // before the items, which ask if he is placing something. The scene needs a vox::Client
