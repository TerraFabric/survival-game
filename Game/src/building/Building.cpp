#include "building/Building.h"

#include "building/BuildingTypes.h"
#include "crafting/Recipes.h"
#include "items/Item.h"
#include "items/ItemTypes.h"
#include "needs/Needs.h"
#include "skills/SkillTypes.h"
#include "skills/Skills.h"
#include "storage/Storage.h"
#include "task/Task.h"

#include <vox/physics/Collision.h>

#include <algorithm>
#include <cmath>

static constexpr float leastSolidLength = 0.1f; // of a short wall, when its ends don't count

glm::vec2 GetWallDirection(float angle)
{
    return {std::cos(angle), -std::sin(angle)}; // as x of a Transform that is turned around y
}

float GetLongestWall(float size, glm::vec2 way)
{
    return size / std::max(std::abs(way.x), std::abs(way.y)); // to the edge of a square: 2 along its sides, 2.83 to a corner
}

std::array<glm::vec2, 2> GetWallEnds(const BuildPlace& place)
{
    const glm::vec2 half = GetWallDirection(place.angle) * place.length * 0.5f;
    return {place.position - half, place.position + half};
}

BuildPlace GetBuildPlace(vox::Entity entity)
{
    const auto& transform = entity.Get<vox::Transform>();
    const float length = entity.Has<Building>() ? entity.Get<Building>().length : entity.Get<Blueprint>().length;
    return {{transform.localPosition.x, transform.localPosition.z}, transform.localRotation.y, length};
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
        if (!(place.length >= shortestWall - tolerance && place.length <= GetLongestWall(type->size.x, GetWallDirection(place.angle)) + tolerance)) return "Not possible"; // also if it isn't a number
    if (!CanReachToBuild(player, place.position)) return "Too far away";

    const vox::Obstacle part = GetMiddlePart(*type, place);
    const std::vector<vox::Obstacle> obstacles = vox::GetObstacles(scene);
    bool blocked = std::any_of(obstacles.begin(), obstacles.end(), [&](const vox::Obstacle& obstacle) { return vox::Overlap(part, obstacle); });
    for (auto [entity, blueprint] : scene.Each<Blueprint>()) // nobody bumps into them, so they are no obstacles
        if (const BuildingType* other = scene.Get<BuildingTypes>().Find(blueprint.type))
            blocked = blocked || vox::Overlap(part, GetMiddlePart(*other, GetBuildPlace(entity)));
    return blocked ? "Something is in the way" : nullptr;
}

std::vector<RecipePart> GetNeeds(const BuildingType& type, float length)
{
    constexpr float tolerance = 0.01f; // for rounding
    std::vector<RecipePart> needs = type.needs;
    if (length <= type.size.x + tolerance) return needs;
    for (RecipePart& part : needs) part.count = static_cast<int>(std::round(static_cast<float>(part.count) * longWallCost));
    return needs;
}

// Only what he has with him
static std::vector<const Item*> FindOwnItems(const Reach& reach)
{
    return FindUsableItems({reach.scene, {}, reach.equipment}); // without a player nothing around him is in reach
}

std::vector<const Item*> FindMaterials(const Reach& reach, vox::Entity blueprint)
{
    std::vector<const Item*> found = FindOwnItems(reach);
    for (auto [entity, ground] : reach.scene.Each<GroundItem>())
        if (glm::distance(entity.GetWorldPosition(), blueprint.GetWorldPosition()) <= materialReach) found.push_back(&ground.item);
    return found;
}

std::string FindMissingToBuild(const Reach& reach, const Skills& skills, vox::Entity blueprint)
{
    const auto& items = reach.scene.Get<ItemTypes>();
    const BuildingType& type = reach.scene.Get<BuildingTypes>().GetAll().at(blueprint.Get<Blueprint>().type);
    if (skills.GetLevel(type.skill) < type.level) return reach.scene.Get<SkillTypes>().Get(type.skill).name + " " + std::to_string(type.level);

    const std::vector<const Item*> own = FindOwnItems(reach);
    for (const std::string& tool : type.tools)
        if (std::none_of(own.begin(), own.end(), [&](const Item* item) { return HasUse(items.Get(item->type), tool); })) return "a tool for " + tool;

    const std::vector<const Item*> materials = FindMaterials(reach, blueprint);
    for (const RecipePart& part : GetNeeds(type, blueprint.Get<Blueprint>().length))
        if (const int missing = part.count - Count(materials, part.type); missing > 0) return items.Get(part.type).name + " x" + std::to_string(missing);
    return "";
}

float GetSeconds(vox::Scene& scene, const Skills& skills, const Moods& moods, const BuildTask& task)
{
    const vox::Entity blueprint = FindThing(scene, task.blueprint); // from the network it can be anything. FinishTask says no to it
    if (!blueprint.IsValid() || !blueprint.Has<Blueprint>()) return 0;
    const BuildingType& type = scene.Get<BuildingTypes>().GetAll().at(blueprint.Get<Blueprint>().type);
    return type.seconds * GetWorkTime(skills.GetLevel(type.skill)) / GetEffects(scene, moods).working;
}

void AddCollider(vox::Entity building, const BuildingType& type)
{
    auto& collider = building.Add<vox::Collider>();
    collider.shape = vox::Collider::Shape::Box;
    collider.size = {building.Get<Building>().length, type.size.z};
    collider.height = type.size.y;
}
