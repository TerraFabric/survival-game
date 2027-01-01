#include "building/Building.h"

#include "building/BuildingTypes.h"
#include "building/Door.h"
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

static constexpr float timeToTakeApart = 0.5f; // of the time to build it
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
    if (!type || IsOpening(*type) || !std::isfinite(place.angle)) return "Not possible";
        if (!(place.length >= shortestWall - tolerance && place.length <= GetLongestWall(type->size.x, GetWallDirection(place.angle)) + tolerance)) return "Not possible"; // also if it isn't a number
    if (!CanReachToBuild(player, place.position)) return "Too far away";

    const vox::Obstacle part = GetMiddlePart(*type, place);
    const std::vector<vox::Obstacle> obstacles = vox::GetObstacles(scene);
    bool blocked = std::any_of(obstacles.begin(), obstacles.end(), [&](const vox::Obstacle& obstacle) { return vox::Overlap(part, obstacle); });
    for (auto [entity, blueprint] : scene.Each<Blueprint>()) // nobody bumps into them, so they are no obstacles
        if (blueprint.wall != 0) continue; // its wall is an obstacle
        else if (const BuildingType* other = scene.Get<BuildingTypes>().Find(blueprint.type))
            blocked = blocked || vox::Overlap(part, GetMiddlePart(*other, GetBuildPlace(entity)));
    return blocked ? "Something is in the way" : nullptr;
}

vox::Entity FindBlueprintOn(vox::Scene& scene, vox::Entity wall)
{
    for (auto [entity, blueprint] : scene.Each<Blueprint>())
        if (blueprint.wall != 0 && blueprint.wall == wall.Get<vox::Networked>().id) return entity;
    return {};
}

const char* FindOpeningProblem(vox::Scene& scene, vox::Entity player, std::uint16_t number, vox::Entity wall)
{
    const auto& types = scene.Get<BuildingTypes>();
    const BuildingType* type = types.Find(number);
    if (!type || !IsOpening(*type)) return "Not possible";
    if (!wall.IsValid() || !wall.Has<Building>() || types.GetAll().at(wall.Get<Building>().type).shape != BuildingShape::Wall) return "Needs a built wall";
    if (!CanReachToBuild(player, GetBuildPlace(wall).position)) return "Too far away";
    if (wall.Get<Building>().opening || FindBlueprintOn(scene, wall).IsValid()) return "Only one in each wall";
    return wall.Get<Building>().length < shortestWallWithOpening ? "This wall is too short" : nullptr;
}

std::vector<RecipePart> GetNeeds(const BuildingType& type, float length)
{
    constexpr float tolerance = 0.01f; // for rounding
    std::vector<RecipePart> needs = type.needs;
    if (length <= type.size.x + tolerance) return needs;
    for (RecipePart& part : needs) part.count = static_cast<int>(std::round(static_cast<float>(part.count) * longWallCost));
    return needs;
}

std::uint16_t GetTypeToTakeApart(vox::Entity entity)
{
    const auto& building = entity.Get<Building>();
    return building.opening.value_or(building.type);
}

std::vector<RecipePart> GetReturned(const BuildingType& type, float length)
{
    constexpr float tolerance = 0.001f; // or 3 could become 2 by rounding
    std::vector<RecipePart> returned = GetNeeds(type, length);
    for (RecipePart& part : returned) part.count = static_cast<int>(static_cast<float>(part.count) * type.comesBack + tolerance);
    return returned;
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

// Such as "a tool for hammering". Empty if he has all of them with him
static std::string FindMissingTool(const Reach& reach, const BuildingType& type)
{
    const auto& items = reach.scene.Get<ItemTypes>();
    const std::vector<const Item*> own = FindOwnItems(reach);
    for (const std::string& tool : type.tools)
        if (std::none_of(own.begin(), own.end(), [&](const Item* item) { return HasUse(items.Get(item->type), tool); })) return "a tool for " + tool;
    return "";
}

std::string FindMissingToTakeApart(const Reach& reach, const BuildingType& type)
{
    return FindMissingTool(reach, type);
}

std::string FindMissingToBuild(const Reach& reach, const Skills& skills, vox::Entity blueprint)
{
    const auto& items = reach.scene.Get<ItemTypes>();
    const BuildingType& type = reach.scene.Get<BuildingTypes>().GetAll().at(blueprint.Get<Blueprint>().type);
    if (skills.GetLevel(type.skill) < type.level) return reach.scene.Get<SkillTypes>().Get(type.skill).name + " " + std::to_string(type.level);
    if (const std::string tool = FindMissingTool(reach, type); !tool.empty()) return tool;

    const std::vector<const Item*> materials = FindMaterials(reach, blueprint);
    for (const RecipePart& part : GetNeeds(type, blueprint.Get<Blueprint>().length))
        if (const int missing = part.count - Count(materials, part.type); missing > 0) return items.Get(part.type).name + " x" + std::to_string(missing);
    return "";
}

static float GetWorkSeconds(vox::Scene& scene, const Skills& skills, const Moods& moods, const BuildingType& type)
{
    return type.seconds * GetWorkTime(skills.GetLevel(type.skill)) / GetEffects(scene, moods).working;
}

float GetSeconds(vox::Scene& scene, const Skills& skills, const Moods& moods, const TakeApartTask& task)
{
    const BuildingType* type = scene.Get<BuildingTypes>().Find(task.type); // from the network too
    return type ? GetWorkSeconds(scene, skills, moods, *type) * timeToTakeApart : 0;
}

float GetSeconds(vox::Scene& scene, const Skills& skills, const Moods& moods, const BuildTask& task)
{
    const vox::Entity blueprint = FindThing(scene, task.blueprint); // from the network it can be anything. FinishTask says no to it
    if (!blueprint.IsValid() || !blueprint.Has<Blueprint>()) return 0;
    return GetWorkSeconds(scene, skills, moods, scene.Get<BuildingTypes>().GetAll().at(blueprint.Get<Blueprint>().type));
}

static void AddCollider(vox::Entity entity, const BuildingType& type, float length)
{
    auto& collider = entity.Add<vox::Collider>();
    collider.shape = vox::Collider::Shape::Box;
    collider.size = {length, type.size.z};
    collider.height = type.size.y;
}

// An entity has only one collider, so each part of a wall with a door is a child.
static vox::Entity AddPart(vox::Scene& scene, vox::Entity wall, const BuildingType& type, float middle, float length)
{
    auto part = scene.CreateEntity();
    part.SetParent(wall);
    part.Get<vox::Transform>().localPosition.x = middle;
    AddCollider(part, type, length);
    return part;
}

void UpdateColliders(vox::Scene& scene, vox::Entity entity)
{
    const auto& types = scene.Get<BuildingTypes>();
    const auto& building = entity.Get<Building>();
    const BuildingType& type = types.GetAll().at(building.type);
    const BuildingType* opening = building.opening ? types.Find(*building.opening) : nullptr;
    const bool isPassage = opening && opening->shape == BuildingShape::Door;
    if (!isPassage)
    {
        for (vox::Entity part : entity.GetChildren()) part.Destroy(); // it had a door
        if (!entity.Has<vox::Collider>()) AddCollider(entity, type, building.length);
        return;
    }

    if (entity.GetChildren().empty()) // the first time
    {
        if (entity.Has<vox::Collider>()) entity.Remove<vox::Collider>();
        const float length = (building.length - opening->size.x) / 2;
        for (float side : {-0.5f, 0.5f}) AddPart(scene, entity, type, side * (building.length - length), length);
    }

    vox::Entity closed = FindClosedDoor(entity);
    if (building.isOpen && closed.IsValid()) closed.Destroy();
    if (!building.isOpen && !closed.IsValid()) AddPart(scene, entity, type, 0, opening->size.x).Add<ClosedDoor>();
}
