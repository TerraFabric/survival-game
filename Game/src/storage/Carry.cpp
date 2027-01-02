#include "storage/Carry.h"

#include "building/Building.h"
#include "items/Containers.h"
#include "items/Equipment.h"
#include "items/ItemTypes.h"
#include "player/Player.h"
#include "storage/StorageTypes.h"

#include <algorithm>
#include <cmath>
#include <vector>

static constexpr float mostStrain = 2;      // times what he can carry easily
static constexpr float carryHeight = 0.35f; // in units, above the ground
static constexpr float beforeHim = 0.45f;   // from his middle to the back of it

static constexpr float touching = 0.01f;    // in units. So much closer is still no collision
static constexpr float nearPush = 6;        // in units. What is further away can't be in the way in one tick
static constexpr float gapToPushed = 0.05f; // in units, between him and what he has turned

vox::Entity FindCarried(vox::Scene& scene, vox::ClientId player)
{
    for (auto [entity, carried] : scene.Each<CarriedBy>())
        if (carried.player == player) return entity;
    return {};
}

bool IsPushed(vox::Entity furniture)
{
    return furniture.Has<CarriedBy>() && furniture.Get<CarriedBy>().push;
}

vox::Transform GetCarriedPlace(vox::Scene& scene, vox::Entity furniture, const vox::Transform& player)
{
    vox::Transform place;
    if (const auto& push = furniture.Get<CarriedBy>().push)
    {
        place.localPosition = {player.localPosition.x + push->offset.x, 0, player.localPosition.z + push->offset.y};
        place.localRotation.y = push->angle;
        return place;
    }
    const float angle = player.localRotation.y;
    const glm::vec2 offset = GetFront(angle) * (beforeHim + GetStorageType(scene, furniture).size.z / 2);
    place.localPosition = player.localPosition + glm::vec3(offset.x, carryHeight, offset.y);
    place.localRotation.y = angle;
    return place;
}

float GetFurnitureWeight(vox::Scene& scene, vox::Entity furniture)
{
    const auto& container = furniture.Get<Storage>().container;
    return GetStorageType(scene, furniture).weight + (container ? GetWeight(scene.Get<ItemTypes>(), *container) : 0);
}

bool CanCarryFurniture(const Equipment& equipment, float weight)
{
    return weight <= equipment.maxWeightInHands * mostStrain;
}

vox::Obstacle GetFurnitureBox(const StorageType& type, glm::vec2 position, float angle)
{
    vox::Obstacle box;
    box.collider.shape = vox::Collider::Shape::Box;
    box.collider.size = {type.size.x, type.size.z};
    box.collider.height = type.size.y;
    box.center = {position.x, 0, position.y};
    box.right = GetWallDirection(angle);
    box.forward = {-box.right.y, box.right.x};
    return box;
}

static bool OverlapsAny(const vox::Obstacle& box, const std::vector<vox::Obstacle>& obstacles)
{
    return std::any_of(obstacles.begin(), obstacles.end(), [&](const vox::Obstacle& obstacle) { return vox::Overlap(box, obstacle); });
}

// Everything around him, without what he pushes
static std::vector<vox::Obstacle> GetObstaclesForPush(vox::Scene& scene, vox::Entity furniture, glm::vec3 player)
{
    return vox::GetObstacles(scene, [&](vox::Entity entity) { return entity == furniture || glm::distance(entity.GetWorldPosition(), player) > nearPush; });
}

// Is there room for both of them, if he stands there?
static bool FitsThere(vox::Scene& scene, const std::vector<vox::Obstacle>& obstacles, vox::Entity furniture, const Push& push, glm::vec3 player)
{
    const vox::Obstacle box = GetFurnitureBox(GetStorageType(scene, furniture), glm::vec2(player.x, player.z) + push.offset, push.angle);
    return vox::IsFree(obstacles, player, playerRadius - touching, playerHeight) && !OverlapsAny(box, obstacles);
}

glm::vec3 PushFurniture(vox::Scene& scene, vox::Entity furniture, glm::vec3 from, glm::vec3 to)
{
    constexpr int halvings = 5; // then less than 1 cm is left
    const Push push = *furniture.Get<CarriedBy>().push;
    const std::vector<vox::Obstacle> obstacles = GetObstaclesForPush(scene, furniture, from);
    const auto fits = [&](glm::vec3 position) { return FitsThere(scene, obstacles, furniture, push, position); };
    if (fits(to)) return to;
    if (!fits(from)) return vox::ResolveCollision(scene, to, playerRadius, playerHeight, [&](vox::Entity entity) { return entity == furniture; }); // someone pushed something into it, and he has to get out

    // As far as it goes along one side of the world, and then along the other. So they slide along a wall.
    glm::vec3 position = from;
    for (const glm::vec3& way : {glm::vec3(to.x - from.x, 0, 0), glm::vec3(0, 0, to.z - from.z)})
    {
        if (fits(position + way))
        {
            position += way;
            continue;
        }
        glm::vec3 part = way;
        for (int i = 0; i < halvings; ++i)
        {
            part *= 0.5f;
            if (fits(position + part)) position += part;
        }
    }
    return position;
}

std::optional<Push> FindTurnedPush(vox::Scene& scene, vox::Entity furniture, glm::vec3 player)
{
    constexpr float step = 0.05f, furthest = 2;
    Push push = *furniture.Get<CarriedBy>().push;
    push.angle = std::remainder(push.angle + glm::radians(45.0f), glm::radians(360.0f));

    // Its corner can be where he stands now. So it goes away from him, or closer, until they just don't touch.
    const glm::vec2 way = glm::length(push.offset) > 0 ? glm::normalize(push.offset) : glm::vec2(0, 1);
    vox::Obstacle body;
    body.collider.radius = playerRadius + gapToPushed;
    body.collider.height = playerHeight;
    float distance = playerRadius;
    while (distance < furthest && vox::Overlap(GetFurnitureBox(GetStorageType(scene, furniture), way * distance, push.angle), body)) distance += step;
    push.offset = way * distance;
    if (!FitsThere(scene, GetObstaclesForPush(scene, furniture, player), furniture, push, player)) return {};
    return push;
}

const char* FindPutDownProblem(vox::Scene& scene, vox::Entity player, std::uint16_t number, glm::vec2 position, float angle)
{
    if (!std::isfinite(angle)) return "Not possible";
    if (!CanReachToBuild(player, position)) return "Too far away"; // also if it isn't a number

    const vox::Obstacle wanted = GetFurnitureBox(scene.Get<StorageTypes>().Get(number), position, angle);
    return OverlapsAny(wanted, vox::GetObstacles(scene)) ? "Something is in the way" : nullptr;
}

float GetSeconds(vox::Scene& scene, const Skills&, const Moods&, const PickUpTask& task)
{
    const vox::Entity furniture = FindThing(scene, task.furniture); // from the network it can be anything. FinishTask says no to it
    return furniture.IsValid() && furniture.Has<Storage>() ? GetStorageType(scene, furniture).liftSeconds : 0;
}
