#include "building/BuildingServer.h"

#include "ServerWorld.h"
#include "building/Building.h"
#include "building/BuildingTypes.h"
#include "crafting/CraftServer.h"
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

static void CreateBuilding(vox::Scene& scene, const vox::Transform& transform, const Blueprint& blueprint)
{
    auto entity = scene.CreateEntity();
    entity.Get<vox::Transform>() = transform;
    entity.Add<Building>(blueprint.type, blueprint.length);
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
        CreateBuilding(scene, transform, blueprint);
    AddExperience(skills.list.at(type.skill), type.experience);
    return TaskResult::Done;
}

void AddBuildingToServer(ServerWorld& world)
{
    world.replication.Register<Blueprint>();
    world.replication.Register<Building>();

    world.server.On<PlaceBlueprintMessage>([&world](vox::ClientId id, const PlaceBlueprintMessage& message) { PlaceBlueprint(world.scene, id, message); });
    world.server.On<PlaceOpeningMessage>([&world](vox::ClientId id, const PlaceOpeningMessage& message) { PlaceOpening(world.scene, id, message); });
    world.server.On<CancelBlueprintMessage>([&world](vox::ClientId id, const CancelBlueprintMessage& message) { CancelBlueprint(world.scene, id, message); });
}
