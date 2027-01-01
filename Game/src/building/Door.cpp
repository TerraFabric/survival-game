#include "building/Door.h"

#include "building/Building.h"
#include "building/BuildingTypes.h"
#include "player/Player.h"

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
    return true;
}
