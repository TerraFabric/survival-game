#include "building/BuildingServer.h"

#include "ServerWorld.h"
#include "building/Building.h"
#include "building/BuildingTypes.h"
#include "building/Door.h"
#include "crafting/CraftServer.h"
#include "items/ItemServer.h"
#include "items/ItemTypes.h"
#include "player/Player.h"
#include "skills/Skills.h"
#include "storage/Storage.h"

static constexpr int mostBlueprints = 100; // of one player. They cost nothing, so someone who cheats could send thousands

// Component of a Blueprint: who placed it, only to count them
struct PlacedBy
{
    vox::ClientId player = 0;
};

static int CountBlueprints(vox::Scene& scene, vox::ClientId player)
{
    int count = 0;
    for (auto [entity, placed] : scene.Each<PlacedBy>()) count += placed.player == player;
    return count;
}

static void PlaceBlueprint(vox::Scene& scene, vox::ClientId id, const PlaceBlueprintMessage& message)
{
    if (FindPlaceProblem(scene, FindPlayer(scene, id), message.type, message.place)) return; // his game says why, before he can ask
    if (CountBlueprints(scene, id) >= mostBlueprints) return;

    auto entity = scene.CreateEntity();
    auto& transform = entity.Get<vox::Transform>();
    transform.localPosition = {message.place.position.x, 0, message.place.position.y};
    transform.localRotation.y = message.place.angle;
    entity.Add<Blueprint>(message.type, message.place.length);
    entity.Add<PlacedBy>(id);
    entity.Add<vox::Networked>();
}

static void PlaceOpening(vox::Scene& scene, vox::ClientId id, const PlaceOpeningMessage& message)
{
    const vox::Entity wall = FindThing(scene, message.wall);
    if (FindOpeningProblem(scene, FindPlayer(scene, id), message.type, wall)) return;
    if (CountBlueprints(scene, id) >= mostBlueprints) return;

    auto entity = scene.CreateEntity();
    entity.Get<vox::Transform>() = wall.Get<vox::Transform>();
    entity.Add<Blueprint>(message.type, scene.Get<BuildingTypes>().Find(message.type)->size.x, message.wall);
    entity.Add<PlacedBy>(id);
    entity.Add<vox::Networked>();
}

static void CancelBlueprint(vox::Scene& scene, vox::ClientId id, const CancelBlueprintMessage& message)
{
    for (auto [entity, networked, blueprint] : scene.Each<vox::Networked, Blueprint>())
        if (networked.id == message.blueprint && networked.id != 0 && CanReachToBuild(FindPlayer(scene, id), GetBuildPlace(entity).position)) entity.Destroy();
}

// From the same places as FindMaterials, and in the same order.
static void UseUpMaterials(const Reach& reach, vox::Entity blueprint, const RecipePart& part)
{
    int needed = UseUp({reach.scene, {}, reach.equipment}, part); // what he has with him
    for (auto [entity, ground] : reach.scene.Each<GroundItem>())
    {
        if (glm::distance(entity.GetWorldPosition(), blueprint.GetWorldPosition()) > materialReach) continue;
        needed = UseUp(ground.item, part, needed);
        if (ground.item.count == 0) entity.Destroy();
    }
}

static void CreateBuilding(vox::Scene& scene, const vox::Transform& transform, const Building& building)
{
    auto entity = scene.CreateEntity();
    entity.Get<vox::Transform>() = transform;
    entity.Add<Building>(building);
    entity.Add<vox::Networked>();
    UpdateColliders(scene, entity);
}

TaskResult FinishTask(vox::Scene& scene, vox::Entity player, const BuildTask& task)
{
    auto entity = FindThing(scene, task.blueprint);
    if (!entity.IsValid()) return TaskResult::NotPossible; // someone canceled it, or was faster
    if (!entity.Has<Blueprint>() || !IsInReach(player, entity)) return TaskResult::NotPossible;

    auto wall = FindThing(scene, entity.Get<Blueprint>().wall); // not valid for what stands on its own
    if (entity.Get<Blueprint>().wall != 0 && !wall.IsValid()) return TaskResult::NotPossible;

    const Reach reach{scene, player, player.Get<Equipment>()};
    auto& skills = player.Get<Skills>();
    if (!FindMissingToBuild(reach, skills, entity).empty()) return TaskResult::Missing;

    const Blueprint blueprint = entity.Get<Blueprint>(); // copies, because the entity is gone before we need them
    const vox::Transform transform = entity.Get<vox::Transform>();
    const BuildingType& type = scene.Get<BuildingTypes>().GetAll().at(blueprint.type);
    for (const RecipePart& part : GetNeeds(type, blueprint.length)) UseUpMaterials(reach, entity, part);
    entity.Destroy();
    if (blueprint.wall != 0)
    {
        wall.Get<Building>().opening = blueprint.type;
        UpdateColliders(scene, wall);
    }
    else
        CreateBuilding(scene, transform, {blueprint.type, blueprint.length});
    AddExperience(skills.list.at(type.skill), type.experience);
    return TaskResult::Done;
}

TaskResult FinishTask(vox::Scene& scene, vox::Entity player, const TakeApartTask& task)
{
    auto entity = FindThing(scene, task.building);
    if (!entity.IsValid()) return TaskResult::NotPossible; // someone was faster
    if (!entity.Has<Building>() || !IsInReach(player, entity)) return TaskResult::NotPossible;
    if (GetTypeToTakeApart(entity) != task.type) return TaskResult::NotPossible; // someone took the door, and he didn't ask for the wall

    const BuildingType& type = scene.Get<BuildingTypes>().GetAll().at(task.type);
    if (!FindMissingToTakeApart({scene, player, player.Get<Equipment>()}, type).empty()) return TaskResult::Missing;

    auto& building = entity.Get<Building>();
    const bool isOpening = IsOpening(type);
    const std::vector<RecipePart> returned = GetReturned(type, isOpening ? type.size.x : building.length);
    const glm::vec3 place = isOpening ? player.GetWorldPosition() : entity.GetWorldPosition(); // the wall is still there, and things would land behind it
    if (isOpening)
    {
        building.opening.reset();
        building.isOpen = false;
        UpdateColliders(scene, entity);
    }
    else
    {
        if (auto blueprint = FindBlueprintOn(scene, entity); blueprint.IsValid()) blueprint.Destroy();
        entity.Destroy();
    }

    const auto& items = scene.Get<ItemTypes>();
    for (const RecipePart& part : returned)
        if (part.count > 0) DropAt(scene, place, CreateItem(items, items.Get(part.type).id, static_cast<std::uint16_t>(part.count)));
    return TaskResult::Done;
}

// To try things while we develop, until there are real houses: two rooms, with a door between them and one to the outside.
static void CreateHouse(vox::Scene& scene)
{
    const auto& types = scene.Get<BuildingTypes>();
    const std::uint16_t wall = types.GetNumber("wall"), door = types.GetNumber("door"), window = types.GetNumber("window");
    const float length = types.GetAll()[wall].size.x;
    const auto add = [&](float x, float z, float angle, std::optional<std::uint16_t> opening = {}) {
        vox::Transform transform;
        transform.localPosition = {x, 0, z};
        transform.localRotation.y = glm::radians(angle);
        CreateBuilding(scene, transform, {wall, length, opening});
    };

    // All corners are on the grid, so players can go on building there.
    for (float x : {-17.0f, -15.0f, -13.0f, -11.0f, -9.0f})
    {
        add(x, -10, 0, x == -15 || x == -9 ? std::optional(window) : std::nullopt);
        add(x, -4, 0, x == -11 ? std::optional(door) : x == -15 ? std::optional(window) : std::nullopt);
    }
    for (float z : {-9.0f, -7.0f, -5.0f})
    {
        const bool isMiddle = z == -7;
        add(-18, z, 90, isMiddle ? std::optional(window) : std::nullopt);
        add(-12, z, 90, isMiddle ? std::optional(door) : std::nullopt);
        add(-8, z, 90);
    }
}

void AddBuildingToServer(ServerWorld& world)
{
    CreateHouse(world.scene);

    world.replication.Register<Blueprint>();
    world.replication.Register<Building>();

    AddDoorsToServer(world);
    world.server.On<PlaceBlueprintMessage>([&world](vox::ClientId id, const PlaceBlueprintMessage& message) { PlaceBlueprint(world.scene, id, message); });
    world.server.On<PlaceOpeningMessage>([&world](vox::ClientId id, const PlaceOpeningMessage& message) { PlaceOpening(world.scene, id, message); });
    world.server.On<CancelBlueprintMessage>([&world](vox::ClientId id, const CancelBlueprintMessage& message) { CancelBlueprint(world.scene, id, message); });
}
