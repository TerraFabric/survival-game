#pragma once

#include "building/Building.h"

#include <vox/assets/LoadMesh.h>
#include <vox/rendering/Mesh.h>

#include <glm/glm.hpp>
#include <map>
#include <memory>
#include <optional>
#include <tuple>
#include <utility>
#include <vector>

// What the Client.cpp files of the buildings share

// Data of the scene: he is placing something. A preview of it follows the mouse until a right click or Esc.
struct BuildMode
{
    std::optional<std::uint16_t> type; // its place in BuildingTypes
    vox::Entity furniture;             // or what he carries, and it stands there without a blueprint. With none of both he isn't placing anything
    int turn = 0;                      // one of the 8 directions, in steps of 45 degrees
    vox::Entity preview;               // only in this game
    bool ends = false;                 // in the next frame, so the click that ends it does nothing else
};

// Data of the scene: a mesh for each type, length and opening, whole or low, made when it is needed
struct BuildingMeshes
{
    vox::MeshDataPieces pieces; // what they are put together from: those of all files in assets/buildings
    std::map<std::tuple<std::uint16_t, int, std::optional<std::uint16_t>, bool>, std::shared_ptr<const vox::Mesh>> meshes; // the length in hundredths of a unit, and last if it is low
    std::map<std::pair<std::uint16_t, bool>, std::shared_ptr<const vox::Mesh>> doorLeaves; // the type of the door, and if it is low
};

// Data of the scene: the room that our player is in, new in every frame
struct Room
{
    bool isInside = false;                  // false: he is outside
    std::vector<vox::Entity> wallsInTheWay; // between the camera and the room
};

// BuildingMeshClient.cpp
// isLow: only for a wall, what is left of it when it would hide the room behind it
std::shared_ptr<const vox::Mesh> GetBuildingMesh(vox::Scene& scene, std::uint16_t type, float length, std::optional<std::uint16_t> opening = {}, bool isLow = false);
std::shared_ptr<const vox::Mesh> GetDoorLeafMesh(vox::Scene& scene, std::uint16_t type, bool isLow); // the part of a door that turns

// RoomClient.cpp
void AddRoom(vox::Scene& scene); // before the system that gives the buildings their meshes

// BuildingClient.cpp
vox::Entity FindPointedBlueprint(vox::Scene& scene); // not if an item or furniture is behind it: these are more important
vox::Entity FindPointedBuilding(vox::Scene& scene);  // under the mouse. Not valid if something else is in front of it
void OrderTakeApart(vox::Scene& scene, vox::Entity building); // he walks there and takes apart what GetTypeToTakeApart says
void OrderCancel(vox::Scene& scene, vox::Entity blueprint);
void OrderBuild(vox::Scene& scene, vox::Entity blueprint); // he walks there and builds it
void ClickBlueprint(vox::Scene& scene, float seconds); // system: a left click builds it. After the papers and before the menu, which closes with a click

// BuildPagesClient.cpp
void UpdateBuildPages(vox::Scene& scene, glm::ivec2 position, glm::ivec2 page); // the pages of the notebook that list what he can build. page: the size of one

// BuildModeClient.cpp
bool IsPlacing(vox::Scene& scene);                          // then a click on the world is only for that
void StartPlacing(vox::Scene& scene, std::uint16_t type);
void UpdateBuildMode(vox::Scene& scene, float seconds);     // system, after the papers and before the menu, which closes with a click
