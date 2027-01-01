#include "storage/Carry.h"

#include "ServerWorld.h"
#include "items/Equipment.h"
#include "player/Player.h"
#include "storage/StorageTypes.h"

#include <vox/physics/Collision.h>

TaskResult FinishTask(vox::Scene& scene, vox::Entity player, const PickUpTask& task)
{
    auto furniture = FindThing(scene, task.furniture);
    if (!furniture.IsValid() || !furniture.Has<Storage>()) return TaskResult::NotPossible;
    if (furniture.Has<CarriedBy>()) return TaskResult::Gone;
    if (!IsInReach(player, furniture) || GetStorageType(scene, furniture).weight == 0) return TaskResult::NotPossible;
    auto& equipment = player.Get<Equipment>();
    if (!HasFreeHands(equipment)) return TaskResult::NoRoom;

    equipment.furnitureWeight = GetFurnitureWeight(scene, furniture); // it stays the same: nobody can put something in until it stands again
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
    AddCollider(furniture, GetStorageType(scene, furniture));
}

TaskResult FinishTask(vox::Scene& scene, vox::Entity player, const PutDownTask& task)
{
    const vox::Entity furniture = FindCarried(scene, player.Get<Player>().id);
    if (!furniture.IsValid()) return TaskResult::NotPossible;
    if (FindPutDownProblem(scene, player, furniture.Get<Storage>().type, task.position, task.angle)) return TaskResult::NotPossible;
    const glm::vec3 feet = player.GetWorldPosition();
    if (glm::distance(glm::vec2(feet.x, feet.z), task.position) > storageReach) return TaskResult::NotPossible;

    PutDown(scene, furniture, task.position, task.angle);
    player.Get<Equipment>().furnitureWeight = 0;
    return TaskResult::Done;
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
    world.scene.AddSystem("MoveCarried", MoveCarried);
}
