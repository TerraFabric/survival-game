#include "storage/Carry.h"

#include "building/Building.h"
#include "building/BuildingClient.h"
#include "controls/Controls.h"
#include "items/ItemClient.h"
#include "notice/NoticeClient.h"
#include "player/PlayerClient.h"
#include "storage/StorageTypes.h"
#include "task/TaskClient.h"
#include "ui/WidgetsClient.h"

#include <vox/network/Client.h>
#include <vox/ui/Ui.h>

#include <deque>
#include <optional>
#include <utility>
#include <vector>

static constexpr float gapToSide = 0.05f;    // in units, between him and the furniture when he takes hold of it
static constexpr float closeToPlace = 0.1f;  // so exactly he walks there

// In the middle of the side that is the closest one to him and has room for him
static std::optional<glm::vec3> FindPlaceToPush(vox::Scene& scene, vox::Entity furniture, glm::vec3 player)
{
    const glm::vec3 middle = furniture.GetWorldPosition(), size = GetStorageType(scene, furniture).size;
    const glm::vec2 right = GetWallDirection(furniture.Get<vox::Transform>().localRotation.y), forward(-right.y, right.x);
    const glm::vec2 toSide = right * (size.x / 2 + playerRadius + gapToSide), toFront = forward * (size.z / 2 + playerRadius + gapToSide);
    const std::vector<vox::Obstacle> obstacles = vox::GetObstacles(scene);

    std::optional<glm::vec3> best;
    for (glm::vec2 offset : {toSide, -toSide, toFront, -toFront})
    {
        const glm::vec3 place = middle + glm::vec3(offset.x, 0, offset.y);
        if (!vox::IsFree(obstacles, place, playerRadius, playerHeight)) continue;
        if (!best || glm::distance(place, player) < glm::distance(*best, player)) best = place;
    }
    return best;
}

void OrderPush(vox::Scene& scene, vox::Entity furniture)
{
    const auto place = FindPlaceToPush(scene, furniture, FindOwnPlayer(scene).GetWorldPosition());
    if (!place)
    {
        ShowNotice(scene, "I can't get there");
        return;
    }
    WalkToTask walk;
    walk.place = place;
    walk.stopDistance = closeToPlace;
    std::deque<Task> tasks = GetTasksToFreeHands(scene);
    tasks.push_front(walk);
    tasks.push_back(PushTask{furniture.Get<vox::Networked>().id});
    ReplaceTasks(scene, std::move(tasks));
}

vox::Entity FindOwnPushed(vox::Scene& scene)
{
    const vox::Entity furniture = FindCarried(scene, scene.Get<vox::Client>().GetId());
    return furniture.IsValid() && IsPushed(furniture) ? furniture : vox::Entity();
}

void LetGoOfPushed(vox::Scene& scene)
{
    if (FindOwnPushed(scene).IsValid()) scene.Get<vox::Client>().Send(LetGoMessage{});
}

static void TurnPushed(vox::Scene& scene, vox::Entity furniture)
{
    for (auto [entity, prediction] : scene.Each<Prediction>()) // only our player
    {
        if (FindTurnedPush(scene, furniture, prediction.movement.position))
            scene.Get<vox::Client>().Send(TurnPushedMessage{});
        else
            ShowNotice(scene, "No room to turn it");
    }
}

void UpdatePushing(vox::Scene& scene, float)
{
    const vox::Entity furniture = FindOwnPushed(scene);
    if (!furniture.IsValid()) return;
    if (WasPressed(scene, Action::UseDoor)) LetGoOfPushed(scene);
    if (IsPlacing(scene)) return; // then R and the place of the signs are for that
    if (WasPressed(scene, Action::Turn)) TurnPushed(scene, furniture);

    const glm::ivec2 room = scene.Get<vox::Ui>().GetSize();
    const glm::ivec2 position(room.x / 2 - keySignStep, room.y - keySignHeight);
    DrawKeySign(scene, position, "icon_hands_small", Action::UseDoor, true);
    DrawKeySign(scene, position + glm::ivec2(keySignStep, 0), "icon_turn", Action::Turn, IsDown(scene, Action::Turn));
}
