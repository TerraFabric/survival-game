#include "building/BuildingClient.h"

#include "building/BuildingTypes.h"
#include "items/ItemClient.h"
#include "shapes/Shapes.h"
#include "ui/ArtClient.h"

#include <vox/network/Client.h>
#include <vox/scene/Components.h>
#include <vox/scene/Raycast.h>

#include <algorithm>
#include <cmath>
#include <vector>

static constexpr glm::vec4 blueprintColor(0.7f, 1.35f, 3.2f, 0.6f); // the brown wood becomes a pale blue
static constexpr float nearHighlight = 1;
static constexpr float farHighlight = 0.6f; // too far away to cancel it
static constexpr float boardHeight = 0.5f;
static constexpr glm::vec3 lightWood(0.56f, 0.43f, 0.29f);
static constexpr glm::vec3 darkWood(0.50f, 0.38f, 0.25f);

// Boards on top of each other, between two posts
static std::shared_ptr<const vox::Mesh> CreateWallMesh(glm::vec3 size)
{
    std::vector<vox::Vertex> vertices;
    const int boards = std::max(1, static_cast<int>(std::round(size.y / boardHeight)));
    const float height = size.y / static_cast<float>(boards);
    for (int i = 0; i < boards; ++i) AddBox(vertices, {0, static_cast<float>(i) * height, 0}, {size.x, height, size.z * 0.7f}, i % 2 == 0 ? lightWood : darkWood);
    for (float side : {-0.5f, 0.5f}) AddBox(vertices, {side * size.x, 0, 0}, {size.z, size.y, size.z}, darkWood);
    return std::make_shared<vox::Mesh>(vertices);
}

std::shared_ptr<const vox::Mesh> GetBuildingMesh(vox::Scene& scene, std::uint16_t type, float length)
{
    const int hundredths = static_cast<int>(std::round(length * 100));
    auto& mesh = scene.Get<BuildingMeshes>().meshes[{type, hundredths}];
    if (!mesh)
    {
        glm::vec3 size = scene.Get<BuildingTypes>().GetAll().at(type).size;
        size.x = static_cast<float>(hundredths) / 100;
        mesh = CreateWallMesh(size);
    }
    return mesh;
}

// System: the replication brings the blueprints, but not how they look.
static void PrepareBlueprints(vox::Scene& scene, float)
{
    for (auto [entity, blueprint] : scene.Each<Blueprint>())
    {
        if (entity.Has<vox::MeshRenderer>()) continue; // done
        entity.Add<vox::MeshRenderer>(GetBuildingMesh(scene, blueprint.type, blueprint.length));
        auto& renderer = entity.Get<vox::MeshRenderer>();
        renderer.castsShadows = false;
        renderer.color = blueprintColor;
    }
}

vox::Entity FindPointedBlueprint(vox::Scene& scene)
{
    if (IsPlacing(scene) || IsMouseOnPaper(scene) || FindPointedItem(scene).IsValid() || FindPointedStorage(scene).IsValid()) return {};
    return vox::Raycast(scene, scene.Get<vox::MouseRay>(), [](vox::Entity entity) { return entity.Has<Blueprint>(); });
}

// System: an outline around the one that is in the menu, or under the mouse.
static void HighlightBlueprint(vox::Scene& scene, float)
{
    const auto& menu = scene.Get<ItemMenu>();
    const vox::Entity marked = menu.IsOpen() ? menu.blueprint : FindPointedBlueprint(scene);
    for (auto [entity, blueprint, renderer] : scene.Each<Blueprint, vox::MeshRenderer>())
    {
        const bool isNear = CanReachToBuild(FindOwnPlayer(scene), GetBuildPlace(entity).position);
        renderer.highlight = entity != marked ? 0 : isNear ? nearHighlight : farHighlight;
    }
}

void OrderCancel(vox::Scene& scene, vox::Entity blueprint)
{
    scene.Get<vox::Client>().Send(CancelBlueprintMessage{blueprint.Get<vox::Networked>().id});
}

void AddBuildingToClient(vox::Scene& scene)
{
    for (const BuildingType& type : scene.Get<BuildingTypes>().GetAll()) CheckPicture(scene, type.icon); // now, and not when he opens the book
    scene.Add<BuildingMeshes>();
    scene.Add<BuildMode>();
    scene.Get<vox::ClientReplication>().Register<Blueprint>();
    scene.AddSystem(PrepareBlueprints);
    scene.AddSystem(HighlightBlueprint);
}
