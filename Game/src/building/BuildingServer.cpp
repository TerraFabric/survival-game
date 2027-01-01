#include "building/Building.h"

#include "ServerWorld.h"
#include "building/BuildingTypes.h"
#include "player/Player.h"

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

static void CancelBlueprint(vox::Scene& scene, vox::ClientId id, const CancelBlueprintMessage& message)
{
    for (auto [entity, networked, blueprint] : scene.Each<vox::Networked, Blueprint>())
        if (networked.id == message.blueprint && networked.id != 0 && CanReachToBuild(FindPlayer(scene, id), GetBuildPlace(entity).position)) entity.Destroy();
}

void AddBuildingToServer(ServerWorld& world)
{
    world.replication.Register<Blueprint>();
    world.server.On<PlaceBlueprintMessage>([&world](vox::ClientId id, const PlaceBlueprintMessage& message) { PlaceBlueprint(world.scene, id, message); });
    world.server.On<CancelBlueprintMessage>([&world](vox::ClientId id, const CancelBlueprintMessage& message) { CancelBlueprint(world.scene, id, message); });
}
