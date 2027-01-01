#include "building/Building.h"

#include "building/BuildingTypes.h"

#include <vox/physics/Collision.h>

#include <algorithm>
#include <cmath>

static constexpr float leastSolidLength = 0.1f; // of a short wall, when its ends don't count

glm::vec2 GetWallDirection(float angle)
{
    return {std::cos(angle), -std::sin(angle)}; // as x of a Transform that is turned around y
}

std::array<glm::vec2, 2> GetWallEnds(const BuildPlace& place)
{
    const glm::vec2 half = GetWallDirection(place.angle) * place.length * 0.5f;
    return {place.position - half, place.position + half};
}

BuildPlace GetBuildPlace(vox::Entity blueprint)
{
    const auto& transform = blueprint.Get<vox::Transform>();
    return {{transform.localPosition.x, transform.localPosition.z}, transform.localRotation.y, blueprint.Get<Blueprint>().length};
}

bool CanReachToBuild(vox::Entity player, glm::vec2 position)
{
    if (!player.IsValid()) return false;
    const glm::vec3 from = player.GetWorldPosition();
    return glm::distance(glm::vec2(from.x, from.z), position) <= buildReach; // also false if it isn't a number
}

// Without its ends, so walls can meet at a corner
static vox::Obstacle GetMiddlePart(const BuildingType& type, const BuildPlace& place)
{
    vox::Obstacle part;
    part.collider.shape = vox::Collider::Shape::Box;
    part.collider.size = {std::max(place.length - 2 * wallEndOverlap, leastSolidLength), type.size.z};
    part.collider.height = type.size.y;
    part.center = {place.position.x, 0, place.position.y};
    part.right = GetWallDirection(place.angle);
    part.forward = {-part.right.y, part.right.x};
    return part;
}

const char* FindPlaceProblem(vox::Scene& scene, vox::Entity player, std::uint16_t number, const BuildPlace& place)
{
    constexpr float tolerance = 0.01f; // for rounding
    const BuildingType* type = scene.Get<BuildingTypes>().Find(number);
    if (!type || !std::isfinite(place.angle)) return "Not possible";
    if (!(place.length >= shortestWall - tolerance && place.length <= type->size.x + tolerance)) return "Not possible"; // also if it isn't a number
    if (!CanReachToBuild(player, place.position)) return "Too far away";

    const vox::Obstacle part = GetMiddlePart(*type, place);
    const std::vector<vox::Obstacle> obstacles = vox::GetObstacles(scene);
    bool blocked = std::any_of(obstacles.begin(), obstacles.end(), [&](const vox::Obstacle& obstacle) { return vox::Overlap(part, obstacle); });
    for (auto [entity, blueprint] : scene.Each<Blueprint>()) // nobody bumps into them, so they are no obstacles
        if (const BuildingType* other = scene.Get<BuildingTypes>().Find(blueprint.type))
            blocked = blocked || vox::Overlap(part, GetMiddlePart(*other, GetBuildPlace(entity)));
    return blocked ? "Something is in the way" : nullptr;
}
