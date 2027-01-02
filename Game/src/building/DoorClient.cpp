#include "building/DoorClient.h"

#include "building/BuildingClient.h"
#include "building/BuildingTypes.h"
#include "controls/Controls.h"
#include "items/ItemClient.h"
#include "notice/NoticeClient.h"
#include "player/Player.h"
#include "storage/Carry.h"
#include "storage/Storage.h"
#include "task/TaskClient.h"

#include <vox/network/Client.h>
#include <vox/scene/Components.h>
#include <vox/scene/Raycast.h>

#include <algorithm>
#include <deque>
#include <utility>

static constexpr float openAngle = glm::radians(90.0f);
static constexpr float secondsToTurn = 0.25f; // only how it looks: the way is free at once
static constexpr float hingeToSide = 0.01f;   // in units, so it doesn't touch the frame
static constexpr float lookAhead = 1.5f;      // in units. So far before a door he asks for it, and hardly ever has to wait. Less than buildingReach
static constexpr float lookStep = 0.25f;
static constexpr float nearHighlight = 1;
static constexpr float farHighlight = 0.6f;   // he has to walk there first

// Component, only in the game: what we see of a door, as a child of the wall. Its place is where it turns
struct DoorLeaf
{
};

static vox::Entity FindLeaf(vox::Entity wall)
{
    for (vox::Entity child : wall.GetChildren())
        if (child.Has<DoorLeaf>()) return child;
    return {};
}

static vox::Entity CreateLeaf(vox::Scene& scene, vox::Entity wall, float width)
{
    auto leaf = scene.CreateEntity();
    leaf.SetParent(wall);
    leaf.Add<DoorLeaf>();
    leaf.Add<vox::MeshRenderer>();
    auto& transform = leaf.Get<vox::Transform>();
    transform.localPosition.x = hingeToSide - width / 2;
    transform.localRotation.y = wall.Get<Building>().isOpen ? openAngle : 0; // it doesn't turn when we see it for the first time
    return leaf;
}

// System: the replication says if it is open, and here it turns. It is low when its wall is.
static void ShowDoors(vox::Scene& scene, float seconds)
{
    const std::vector<vox::Entity>& inTheWay = scene.Get<Room>().wallsInTheWay;
    for (auto [entity, building] : scene.Each<Building>())
    {
        if (!HasDoor(scene, entity)) continue;
        const std::uint16_t type = *building.opening;
        vox::Entity leaf = FindLeaf(entity);
        if (!leaf.IsValid()) leaf = CreateLeaf(scene, entity, scene.Get<BuildingTypes>().GetAll().at(type).size.x);

        float& angle = leaf.Get<vox::Transform>().localRotation.y;
        const float step = openAngle / secondsToTurn * seconds;
        angle = building.isOpen ? std::min(angle + step, openAngle) : std::max(angle - step, 0.0f);

        auto& renderer = leaf.Get<vox::MeshRenderer>();
        const bool isLow = std::find(inTheWay.begin(), inTheWay.end(), entity) != inTheWay.end();
        renderer.shadowMesh = GetDoorLeafMesh(scene, type, false);
        renderer.mesh = GetDoorLeafMesh(scene, type, isLow);
    }
}

vox::Entity FindPointedDoor(vox::Scene& scene)
{
    if (IsPlacing(scene) || IsMouseOnPaper(scene)) return {};
    const auto& ray = scene.Get<vox::MouseRay>();
    const vox::Entity leaf = vox::Raycast(scene, ray, [](vox::Entity entity) { return entity.Has<DoorLeaf>(); });
    if (!leaf.IsValid()) return {}; // nearly always, so the question below is rare

    const vox::Entity wall = leaf.GetParent(); // its box is around the door, so it would always be in front
    const vox::Entity first = vox::Raycast(scene, ray, [&](vox::Entity entity) { return entity != wall && CanBePointedAt(entity); });
    return first == leaf ? wall : vox::Entity();
}

// System: an outline around the one that is in the menu, or under the mouse.
static void HighlightDoor(vox::Scene& scene, float)
{
    const auto& menu = scene.Get<ItemMenu>();
    const vox::Entity marked = menu.IsOpen() ? menu.building : FindPointedDoor(scene);
    for (auto [entity, renderer] : scene.Each<DoorLeaf, vox::MeshRenderer>())
    {
        const vox::Entity wall = entity.GetParent();
        renderer.highlight = wall != marked ? 0 : IsInReach(FindOwnPlayer(scene), wall) ? nearHighlight
                                                                                         : farHighlight;
    }
}

bool AskForDoor(vox::Scene& scene, vox::Entity wall, bool isOpen)
{
    if (!isOpen && !IsDoorwayFree(scene, wall))
    {
        ShowNotice(scene, "Something is in the way");
        return false;
    }
    scene.Get<vox::Client>().Send(SetDoorMessage{wall.Get<vox::Networked>().id, isOpen});
    return true;
}

static vox::Entity FindNearestDoor(vox::Scene& scene, vox::Entity player)
{
    vox::Entity nearest;
    float shortest = buildingReach;
    for (auto [entity] : scene.Each<DoorLeaf>())
    {
        const vox::Entity wall = entity.GetParent();
        const float distance = glm::distance(wall.GetWorldPosition(), player.GetWorldPosition());
        if (distance > shortest) continue;
        nearest = wall;
        shortest = distance;
    }
    return nearest;
}

void UseDoors(vox::Scene& scene, float)
{
    const vox::Entity player = FindOwnPlayer(scene);
    if (!player.IsValid()) return;

    vox::Entity wall;
    if (WasClicked(scene)) wall = FindPointedDoor(scene);
    if (WasPressed(scene, Action::UseDoor) && !FindOwnPushed(scene).IsValid()) wall = FindNearestDoor(scene, player);
    if (!wall.IsValid()) return;

    const bool isOpen = !wall.Get<Building>().isOpen;
    if (IsInReach(player, wall))
    {
        AskForDoor(scene, wall, isOpen); // it is no task, so he can go on walking
        return;
    }
    const vox::NetworkId id = wall.Get<vox::Networked>().id;
    ReplaceTasks(scene, {WalkToTask{id}, DoorTask{id, isOpen}});
}

vox::Entity FindClosedDoorOnWay(vox::Scene& scene, glm::vec3 position, const std::vector<glm::vec3>& corners)
{
    float left = lookAhead;
    for (const glm::vec3& corner : corners)
    {
        const float length = glm::distance(position, corner);
        for (float way = 0; way < std::min(length, left); way += lookStep)
            for (auto [entity] : scene.Each<ClosedDoor>())
                if (const vox::Entity wall = entity.GetParent(); IsInDoorway(scene, wall, glm::mix(position, corner, way / length))) return wall;
        left -= length;
        if (left <= 0) break;
        position = corner;
    }
    return {};
}

void AddDoorsToClient(vox::Scene& scene)
{
    scene.AddSystem("ShowDoors", ShowDoors);
    scene.AddSystem("HighlightDoor", HighlightDoor);
}
