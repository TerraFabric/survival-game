#include "storage/Carry.h"

#include "ServerWorld.h"
#include "items/Equipment.h"
#include "player/Player.h"
#include "storage/StorageTypes.h"

#include <vox/physics/Collision.h>

// To carry or to push it. Done if he can
static TaskResult CheckFurniture(vox::Scene& scene, vox::Entity player, vox::Entity furniture)
{
    if (!furniture.IsValid() || !furniture.Has<Storage>()) return TaskResult::NotPossible;
    if (furniture.Has<CarriedBy>()) return TaskResult::Gone;
    if (!IsInReach(player, furniture) || GetStorageType(scene, furniture).weight == 0) return TaskResult::NotPossible;
    return HasFreeHands(player.Get<Equipment>()) ? TaskResult::Done : TaskResult::NoRoom;
}

TaskResult FinishTask(vox::Scene& scene, vox::Entity player, const PushTask& task)
{
    auto furniture = FindThing(scene, task.furniture);
    if (const TaskResult result = CheckFurniture(scene, player, furniture); result != TaskResult::Done) return result;

    const glm::vec3 offset = furniture.GetWorldPosition() - player.GetWorldPosition();
    player.Get<Equipment>().furnitureWeight = GetFurnitureWeight(scene, furniture);
    furniture.Add<CarriedBy>(player.Get<Player>().id, Push{{offset.x, offset.z}, furniture.Get<vox::Transform>().localRotation.y});
    return TaskResult::Done;
}

TaskResult FinishTask(vox::Scene& scene, vox::Entity player, const PickUpTask& task)
{
    auto furniture = FindThing(scene, task.furniture);
    if (const TaskResult result = CheckFurniture(scene, player, furniture); result != TaskResult::Done) return result;
    auto& equipment = player.Get<Equipment>();
    const float weight = GetFurnitureWeight(scene, furniture);
    if (!CanCarryFurniture(equipment, weight)) return TaskResult::TooHeavy;

    equipment.furnitureWeight = weight; // it stays the same: nobody can put something in until it stands again
    furniture.Add<CarriedBy>(player.Get<Player>().id);
    furniture.Remove<vox::Collider>();
    return TaskResult::Done;
}

// It stands there and is furniture again
static void PutDown(vox::Scene& scene, vox::Entity furniture, glm::vec2 position, float angle)
{
    furniture.Remove<CarriedBy>();
    auto& transform = furniture.Get<vox::Transform>();
    transform.localPosition = {position.x, 0, position.y};
    transform.localRotation = {0, angle, 0};
    if (!furniture.Has<vox::Collider>()) AddCollider(furniture, GetStorageType(scene, furniture)); // what he pushed has it still
}

TaskResult FinishTask(vox::Scene& scene, vox::Entity player, const PutDownTask& task)
{
    const vox::Entity furniture = FindCarried(scene, player.Get<Player>().id);
    if (!furniture.IsValid() || IsPushed(furniture)) return TaskResult::NotPossible;
    if (FindPutDownProblem(scene, player, furniture.Get<Storage>().type, task.position, task.angle)) return TaskResult::NotPossible;
    const glm::vec3 feet = player.GetWorldPosition();
    if (glm::distance(glm::vec2(feet.x, feet.z), task.position) > storageReach) return TaskResult::NotPossible;

    PutDown(scene, furniture, task.position, task.angle);
    player.Get<Equipment>().furnitureWeight = 0;
    return TaskResult::Done;
}

static void LetGo(vox::Scene& scene, vox::ClientId id)
{
    auto furniture = FindCarried(scene, id);
    if (!furniture.IsValid() || !IsPushed(furniture)) return;
    furniture.Remove<CarriedBy>();
    FindPlayer(scene, id).Get<Equipment>().furnitureWeight = 0;
}

static void TurnPushed(vox::Scene& scene, vox::ClientId id)
{
    const vox::Entity furniture = FindCarried(scene, id), player = FindPlayer(scene, id);
    if (!furniture.IsValid() || !IsPushed(furniture) || !player.IsValid()) return;
    if (const auto turned = FindTurnedPush(scene, furniture, player.GetWorldPosition())) furniture.Get<CarriedBy>().push = turned; // his game says it if there is no room
}

// System: it goes where he goes. If he left the game, it stays where he was.
static void MoveCarried(vox::Scene& scene, float)
{
    for (auto [entity, transform, carried] : scene.Each<vox::Transform, CarriedBy>())
    {
        const vox::Entity player = FindPlayer(scene, carried.player);
        if (player.IsValid())
            transform = GetCarriedPlace(scene, entity, player.Get<vox::Transform>());
        else
            PutDown(scene, entity, {transform.localPosition.x, transform.localPosition.z}, transform.localRotation.y);
    }
}

void AddCarryToServer(ServerWorld& world)
{
    world.replication.Register<CarriedBy>();
    world.server.On<LetGoMessage>([&world](vox::ClientId id, const LetGoMessage&) { LetGo(world.scene, id); });
    world.server.On<TurnPushedMessage>([&world](vox::ClientId id, const TurnPushedMessage&) { TurnPushed(world.scene, id); });
    world.scene.AddSystem("MoveCarried", MoveCarried);
}
