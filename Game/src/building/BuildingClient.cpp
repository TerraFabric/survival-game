#include "building/BuildingClient.h"

#include "building/BuildingTypes.h"
#include "building/Door.h"
#include "items/ItemClient.h"
#include "ui/ArtClient.h"
#include "items/ItemTypes.h"
#include "task/TaskClient.h"
#include "notice/NoticeClient.h"
#include "skills/Skills.h"
#include "storage/Storage.h"

#include <vox/assets/Assets.h>
#include <vox/network/Client.h>
#include <vox/scene/Components.h>
#include <vox/scene/Raycast.h>
#include <vox/ui/Ui.h>

#include <algorithm>
#include <vector>
#include <string>
#include <utility>
#include <deque>

static constexpr glm::vec4 blueprintColor(0.7f, 1.35f, 3.2f, 0.6f); // the brown wood becomes a pale blue
static constexpr float nearHighlight = 1;
static constexpr float farHighlight = 0.6f; // too far away to cancel it, or he has to walk there first
static constexpr int textAboveMouse = 14; // in pixels of the UI
static constexpr int lineHeight = 16;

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

// System: the same for what is built, and here he can't walk through it either. A wall looks different when it gets a window or a door,
// and it is low while it would hide the room that our player is in. Its shadow stays, or the light in the room would change.
static void PrepareBuildings(vox::Scene& scene, float)
{
    const std::vector<vox::Entity>& inTheWay = scene.Get<Room>().wallsInTheWay;
    for (auto [entity, building] : scene.Each<Building>())
    {
        if (!entity.Has<vox::MeshRenderer>()) entity.Add<vox::MeshRenderer>();
        UpdateColliders(scene, entity);
        auto& renderer = entity.Get<vox::MeshRenderer>();
        const bool isLow = std::find(inTheWay.begin(), inTheWay.end(), entity) != inTheWay.end();
        renderer.shadowMesh = GetBuildingMesh(scene, building.type, building.length, building.opening);
        renderer.mesh = isLow ? GetBuildingMesh(scene, building.type, building.length, building.opening, true) : renderer.shadowMesh;
    }
}

vox::Entity FindPointedBlueprint(vox::Scene& scene)
{
    if (IsPlacing(scene) || IsMouseOnPaper(scene)) return {};
    const vox::Entity blueprint = vox::Raycast(scene, scene.Get<vox::MouseRay>(), [](vox::Entity entity) { return entity.Has<Blueprint>(); });
    if (!blueprint.IsValid()) return {}; // nearly always, so the two questions below are rare
    return FindPointedItem(scene).IsValid() || FindPointedStorage(scene).IsValid() ? vox::Entity() : blueprint;
}

// System: an outline around the one that is in the menu, or under the mouse.
static void HighlightBlueprint(vox::Scene& scene, float)
{
    const auto& menu = scene.Get<ItemMenu>();
    const vox::Entity marked = menu.IsOpen() ? menu.blueprint : FindPointedBlueprint(scene);
    for (auto [entity, blueprint, renderer] : scene.Each<Blueprint, vox::MeshRenderer>())
    {
        const bool isNear = CanReachToBuild(FindOwnPlayer(scene), GetBuildPlace(entity).position);
        renderer.highlight = entity != marked ? 0 : isNear ? nearHighlight
                                                           : farHighlight;
    }
}

vox::Entity FindPointedBuilding(vox::Scene& scene)
{
    if (IsPlacing(scene) || IsMouseOnPaper(scene)) return {};
    const vox::Entity pointed = vox::Raycast(scene, scene.Get<vox::MouseRay>(), CanBePointedAt);
    if (!pointed.IsValid()) return {};
    const vox::Entity building = pointed.Has<Building>() ? pointed : pointed.GetParent(); // or it is the door in it
    return building.IsValid() && building.Has<Building>() ? building : vox::Entity();
}

// System: an outline around the one in the menu, so he sees what he would take apart. A door has its own, see HighlightDoor.
static void HighlightBuilding(vox::Scene& scene, float)
{
    const vox::Entity marked = scene.Get<ItemMenu>().building;
    for (auto [entity, building, renderer] : scene.Each<Building, vox::MeshRenderer>())
    {
        const bool isMarked = entity == marked && !HasDoor(scene, entity);
        renderer.highlight = !isMarked ? 0 : IsInReach(FindOwnPlayer(scene), entity) ? nearHighlight
                                                                                     : farHighlight;
    }
}

// System: what the one under the mouse needs, and how much of it is there. Such as "Plank 4 / 6", one line for each material
static void ShowMaterials(vox::Scene& scene, float)
{
    const vox::Entity pointed = FindPointedBlueprint(scene);
    if (!pointed.IsValid() || scene.Get<ItemMenu>().IsOpen() || IsTaskRunning(scene)) return; // the bar above him needs the place

    const auto& blueprint = pointed.Get<Blueprint>();
    const std::vector<RecipePart> needs = GetNeeds(scene.Get<BuildingTypes>().GetAll().at(blueprint.type), blueprint.length);
    const std::vector<const Item*> materials = FindMaterials(GetReach(scene), pointed);
    glm::ivec2 position = scene.Get<vox::Ui>().GetMouse() - glm::ivec2(0, textAboveMouse + lineHeight * (static_cast<int>(needs.size()) - 1));
    for (const RecipePart& part : needs)
    {
        const std::string& name = scene.Get<ItemTypes>().Get(part.type).name;
        WriteTextOverWorld(scene, position, name + " " + std::to_string(Count(materials, part.type)) + " / " + std::to_string(part.count));
        position.y += lineHeight;
    }
}

void OrderBuild(vox::Scene& scene, vox::Entity blueprint)
{
    const vox::NetworkId id = blueprint.Get<vox::Networked>().id;
    std::deque<Task> tasks{BuildTask{id}};
    if (!IsInReach(FindOwnPlayer(scene), blueprint)) tasks.push_front(WalkToTask{id});
    ReplaceTasks(scene, std::move(tasks));
}

void ClickBlueprint(vox::Scene& scene, float)
{
    if (!WasClicked(scene)) return;
    const vox::Entity blueprint = FindPointedBlueprint(scene);
    if (!blueprint.IsValid()) return;
    const std::string missing = FindMissingToBuild(GetReach(scene), scene.Get<Skills>(), blueprint);
    if (missing.empty())
        OrderBuild(scene, blueprint);
    else
        ShowNotice(scene, "I need " + missing);
}

void OrderTakeApart(vox::Scene& scene, vox::Entity building)
{
    const vox::NetworkId id = building.Get<vox::Networked>().id;
    std::deque<Task> tasks{TakeApartTask{id, GetTypeToTakeApart(building)}};
    if (!IsInReach(FindOwnPlayer(scene), building)) tasks.push_front(WalkToTask{id});
    ReplaceTasks(scene, std::move(tasks));
}

void OrderCancel(vox::Scene& scene, vox::Entity blueprint)
{
    scene.Get<vox::Client>().Send(CancelBlueprintMessage{blueprint.Get<vox::Networked>().id});
}

void AddBuildingToClient(vox::Scene& scene, vox::Assets& assets)
{
    auto& meshes = scene.Add<BuildingMeshes>();
    for (const BuildingType& type : scene.Get<BuildingTypes>().GetAll())
    {
        CheckPicture(scene, type.icon); // now, and not when he opens the book
        const auto pieces = assets.GetMeshData("buildings/" + type.id + ".glb");
        meshes.pieces.insert(pieces->begin(), pieces->end());
    }
    scene.Add<BuildMode>();
    scene.Get<vox::ClientReplication>().Register<Blueprint>();
    scene.Get<vox::ClientReplication>().Register<Building>();
    scene.AddSystem("PrepareBlueprints", PrepareBlueprints);
    AddRoom(scene);
    scene.AddSystem("PrepareBuildings", PrepareBuildings);
    scene.AddSystem("HighlightBlueprint", HighlightBlueprint);
    scene.AddSystem("HighlightBuilding", HighlightBuilding);
    scene.AddSystem("ShowMaterials", ShowMaterials);
    AddDoorsToClient(scene);
}
