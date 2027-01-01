#include "storage/Carry.h"

#include "building/Building.h"
#include "items/Containers.h"
#include "items/ItemTypes.h"
#include "player/Player.h"
#include "storage/StorageTypes.h"

#include <vox/physics/Collision.h>

#include <cmath>

static constexpr float carryHeight = 0.35f; // in units, above the ground
static constexpr float beforeHim = 0.45f;   // from his middle to the back of it

vox::Entity FindCarried(vox::Scene& scene, vox::ClientId player)
{
    for (auto [entity, carried] : scene.Each<CarriedBy>())
        if (carried.player == player) return entity;
    return {};
}

vox::Transform GetCarriedPlace(vox::Scene& scene, vox::Entity furniture, const vox::Transform& player)
{
    const float angle = player.localRotation.y;
    const glm::vec2 offset = GetFront(angle) * (beforeHim + GetStorageType(scene, furniture).size.z / 2);
    vox::Transform place;
    place.localPosition = player.localPosition + glm::vec3(offset.x, carryHeight, offset.y);
    place.localRotation.y = angle;
    return place;
}

float GetFurnitureWeight(vox::Scene& scene, vox::Entity furniture)
{
    const auto& container = furniture.Get<Storage>().container;
    return GetStorageType(scene, furniture).weight + (container ? GetWeight(scene.Get<ItemTypes>(), *container) : 0);
}

const char* FindPutDownProblem(vox::Scene& scene, vox::Entity player, std::uint16_t number, glm::vec2 position, float angle)
{
    if (!std::isfinite(angle)) return "Not possible";
    if (!CanReachToBuild(player, position)) return "Too far away"; // also if it isn't a number

    const StorageType& type = scene.Get<StorageTypes>().Get(number);
    vox::Obstacle wanted;
    wanted.collider.shape = vox::Collider::Shape::Box;
    wanted.collider.size = {type.size.x, type.size.z};
    wanted.collider.height = type.size.y;
    wanted.center = {position.x, 0, position.y};
    wanted.right = GetWallDirection(angle);
    wanted.forward = {-wanted.right.y, wanted.right.x};
    for (const vox::Obstacle& obstacle : vox::GetObstacles(scene))
        if (vox::Overlap(wanted, obstacle)) return "Something is in the way";
    return nullptr;
}

float GetSeconds(vox::Scene& scene, const Skills&, const Moods&, const PickUpTask& task)
{
    const vox::Entity furniture = FindThing(scene, task.furniture); // from the network it can be anything. FinishTask says no to it
    return furniture.IsValid() && furniture.Has<Storage>() ? GetStorageType(scene, furniture).liftSeconds : 0;
}
