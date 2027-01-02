#include "building/BuildingClient.h"

#include "building/BuildingTypes.h"

#include <vox/rendering/MeshBuilder.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>
#include <string>

// How buildings look: pieces from tools/blender/building_pieces.blend, put together here. A wall can have any length, so it can't be one model.

static constexpr float boardHeight = 0.25f;
static constexpr float beamHeight = 0.12f;  // on top of a wall
static constexpr float beamAboveTop = 0.02f; // so it covers the boards and posts
static constexpr float lowWallHeight = 0.5f; // two boards
static constexpr float postWidth = 0.23f;
static constexpr float nailToEnd = 0.22f;
static constexpr float postDistance = 1.4f; // in a fence, about that much
static constexpr float postToRailEnd = 0.02f; // so the nails are on the posts
static constexpr std::array railHeights = {0.3f, 0.72f};
static constexpr std::array boards = {"wall_board_a", "wall_board_b", "wall_board_c", "wall_board_a", "wall_board_c"}; // from below, and then again

static const vox::MeshData& GetPiece(const vox::MeshDataPieces& pieces, const std::string& name)
{
    const auto found = pieces.find(name);
    if (found == pieces.end()) throw std::runtime_error("There is no \"" + name + "\" in the pieces of the buildings");
    return found->second;
}

// Pieces such as boards are 1 unit long in the file.
static vox::PiecePlace GetPlaceOfLength(glm::vec3 position, float length)
{
    return {position, {length, 1, 1}, {length, 1}};
}

static void AddBoard(vox::MeshBuilder& builder, const vox::MeshDataPieces& pieces, int number, float middle, float length)
{
    const float bottom = static_cast<float>(number) * boardHeight;
    builder.Add(GetPiece(pieces, boards[number % boards.size()]), GetPlaceOfLength({middle, bottom, 0}, length));
}

// Boards on top of each other, between two posts. Those beside an opening are in two parts
static std::shared_ptr<const vox::Mesh> CreateWallMesh(const vox::MeshDataPieces& pieces, const BuildingType& type, float length, const BuildingType* opening, bool isLow)
{
    vox::MeshBuilder builder;
    const float height = isLow ? lowWallHeight : type.size.y;
    const int count = static_cast<int>(std::round(height / boardHeight));
    for (int i = 0; i < count; ++i)
    {
        const float middle = (static_cast<float>(i) + 0.5f) * boardHeight;
        const bool isCut = opening && middle > opening->sill && middle < opening->sill + opening->size.y;
        const float part = isCut ? (length - opening->size.x) / 2 : length;
        if (!isCut) AddBoard(builder, pieces, i, 0, length);
        for (float side : {-0.5f, 0.5f})
        {
            if (isCut) AddBoard(builder, pieces, i, side * (length - part), part);
            if (i % 2 == 0) builder.Add(GetPiece(pieces, "wall_nail"), {{side * (length - 2 * nailToEnd), static_cast<float>(i) * boardHeight, 0}});
        }
    }

    // A low wall is cut off in the middle of a door, so there the beam is in two parts as well, and a post ends each of them.
    const bool hasGap = isLow && opening && opening->sill < height;
    const float beam = hasGap ? (length - opening->size.x) / 2 : length;
    const float postStretch = height / type.size.y;
    const auto addPost = [&](float x) { builder.Add(GetPiece(pieces, "wall_post"), {{x, 0, 0}, {1, postStretch, 1}, {postStretch, 1}}); };
    for (float side : {-0.5f, 0.5f})
    {
        addPost(side * length);
        if (hasGap) addPost(side * (opening->size.x + postWidth));
        if (hasGap || side > 0) builder.Add(GetPiece(pieces, "wall_beam"), GetPlaceOfLength({side * (length - beam), height + beamAboveTop - beamHeight, 0}, beam));
    }
    if (opening && !isLow) builder.Add(GetPiece(pieces, opening->id + "_frame"));
    return builder.Build();
}

// Two rails on one side of the posts
static std::shared_ptr<const vox::Mesh> CreateFenceMesh(const vox::MeshDataPieces& pieces, float length)
{
    vox::MeshBuilder builder;
    const int gaps = std::max(1, static_cast<int>(std::round(length / postDistance)));
    for (int i = 0; i <= gaps; ++i)
    {
        const float x = (static_cast<float>(i) / static_cast<float>(gaps) - 0.5f) * length;
        builder.Add(GetPiece(pieces, "fence_post"), {{x, 0, 0}});
        for (float height : railHeights) builder.Add(GetPiece(pieces, "fence_nail"), {{x, height, 0}});
    }
    for (float height : railHeights) builder.Add(GetPiece(pieces, "fence_rail"), GetPlaceOfLength({0, height, 0}, length + 2 * postToRailEnd));
    return builder.Build();
}

// Only for the blueprint and the preview: the frame, and something in it that the mouse can point at
static std::shared_ptr<const vox::Mesh> CreateOpeningMesh(const vox::MeshDataPieces& pieces, const BuildingType& opening)
{
    vox::MeshBuilder builder;
    builder.Add(GetPiece(pieces, opening.id + "_frame"));
    builder.Add(GetPiece(pieces, opening.id + "_blueprint"));
    return builder.Build();
}

// opening: what is in this wall. nullptr if there is nothing
static std::shared_ptr<const vox::Mesh> CreateBuildingMesh(const vox::MeshDataPieces& pieces, const BuildingType& type, float length, const BuildingType* opening, bool isLow)
{
    switch (type.shape)
    {
    case BuildingShape::Wall: return CreateWallMesh(pieces, type, length, opening, isLow);
    case BuildingShape::Fence: return CreateFenceMesh(pieces, length);
    case BuildingShape::Window:
    case BuildingShape::Door: return CreateOpeningMesh(pieces, type);
    }
    return nullptr;
}

std::shared_ptr<const vox::Mesh> GetDoorLeafMesh(vox::Scene& scene, std::uint16_t type, bool isLow)
{
    auto& buildings = scene.Get<BuildingMeshes>();
    auto& mesh = buildings.doorLeaves[{type, isLow}];
    if (!mesh)
    {
        vox::MeshBuilder builder;
        builder.Add(GetPiece(buildings.pieces, scene.Get<BuildingTypes>().GetAll().at(type).id + (isLow ? "_leaf_low" : "_leaf")));
        mesh = builder.Build();
    }
    return mesh;
}

std::shared_ptr<const vox::Mesh> GetBuildingMesh(vox::Scene& scene, std::uint16_t type, float length, std::optional<std::uint16_t> opening, bool isLow)
{
    const int hundredths = static_cast<int>(std::round(length * 100));
    auto& buildings = scene.Get<BuildingMeshes>();
    auto& mesh = buildings.meshes[{type, hundredths, opening, isLow}];
    if (!mesh)
    {
        const auto& types = scene.Get<BuildingTypes>();
        mesh = CreateBuildingMesh(buildings.pieces, types.GetAll().at(type), static_cast<float>(hundredths) / 100, opening ? types.Find(*opening) : nullptr, isLow);
    }
    return mesh;
}
