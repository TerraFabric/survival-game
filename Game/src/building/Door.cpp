#include "building/Door.h"

#include "building/Building.h"
#include "building/BuildingTypes.h"
#include "player/Player.h"
#include "storage/Storage.h"

#include <vox/physics/Collision.h>

#include <cmath>

// nullptr if this wall has no door
static const BuildingType* FindDoorType(vox::Scene& scene, vox::Entity wall)
{
    if (!wall.IsValid() || !wall.Has<Building>() || !wall.Get<Building>().opening) return nullptr;
    const BuildingType* opening = scene.Get<BuildingTypes>().Find(*wall.Get<Building>().opening);
    return opening && opening->shape == BuildingShape::Door ? opening : nullptr;
}

bool HasDoor(vox::Scene& scene, vox::Entity wall)
{
    return FindDoorType(scene, wall) != nullptr;
}

vox::Entity FindClosedDoor(vox::Entity wall)
{
    for (vox::Entity child : wall.GetChildren())
        if (child.Has<ClosedDoor>()) return child;
    return {};
}

bool IsInDoorway(vox::Scene& scene, vox::Entity wall, glm::vec3 position)
{
    constexpr float tolerance = 0.01f; // touching it is fine, as after walking against it
    const BuildingType* door = FindDoorType(scene, wall);
    if (!door) return false;
    const float thickness = scene.Get<BuildingTypes>().GetAll().at(wall.Get<Building>().type).size.z;
    const glm::vec3 fromMiddle = glm::inverse(wall.GetWorldMatrix()) * glm::vec4(position, 1); // along the wall is x
    return std::abs(fromMiddle.x) < door->size.x / 2 && std::abs(fromMiddle.z) < thickness / 2 + playerRadius - tolerance;
}

bool IsDoorwayFree(vox::Scene& scene, vox::Entity wall)
{
    for (auto [entity, player] : scene.Each<Player>())
        if (IsInDoorway(scene, wall, entity.GetWorldPosition())) return false;

    const glm::mat4 world = wall.GetWorldMatrix();
    vox::Obstacle door;
    door.collider.shape = vox::Collider::Shape::Box;
    door.collider.size = {FindDoorType(scene, wall)->size.x, scene.Get<BuildingTypes>().GetAll().at(wall.Get<Building>().type).size.z};
    door.center = wall.GetWorldPosition();
    door.right = {world[0].x, world[0].z};
    door.forward = {world[2].x, world[2].z};
    for (const vox::Obstacle& furniture : vox::GetObstacles(scene, [](vox::Entity entity) { return !entity.Has<Storage>(); }))
        if (vox::Overlap(door, furniture)) return false;
    return true;
}
