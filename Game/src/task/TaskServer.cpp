#include "task/Task.h"

#include "ServerWorld.h"
#include "crafting/CraftServer.h"
#include "items/ItemServer.h"
#include "needs/Needs.h"
#include "player/Player.h"
#include "skills/Skills.h"
#include "building/BuildingServer.h"
#include "storage/Carry.h"

template <typename T>
static void StartTask(vox::Scene& scene, vox::ClientId id, const StartTaskMessage<T>& message)
{
    auto player = FindPlayer(scene, id);
    if (!player.IsValid()) return;
    player.Remove<CurrentTask>(); // it replaces what he was doing
    player.Add<CurrentTask>(message.task, message.request, GetSeconds(scene, player.Get<Skills>(), player.Get<Moods>(), message.task));
}

static void StopTask(vox::Scene& scene, vox::ClientId id)
{
    if (auto player = FindPlayer(scene, id); player.IsValid()) player.Remove<CurrentTask>();
}

// System: counts the time. Everything is checked at the end, because until then others can take the item,
// and he only arrives now if his last steps are still on the way to us.
static void UpdateCurrentTasks(vox::Scene& scene, vox::Server& server, float seconds)
{
    for (auto [entity, player, current] : scene.Each<Player, CurrentTask>())
    {
        current.secondsLeft -= seconds;
        if (current.secondsLeft > 0) continue;

        // Calls the FinishTask that fits the task.
        const vox::Entity who = entity;
        const TaskResult result = std::visit([&](const auto& task) { return FinishTask(scene, who, task); }, current.task);
        server.Send(player.id, TaskEndedMessage{current.request, result});
        entity.Remove<CurrentTask>();
    }
}

// A game can ask for tasks of this type.
template <typename T>
static void AllowTask(ServerWorld& world)
{
    world.server.On<StartTaskMessage<T>>([&world](vox::ClientId id, const StartTaskMessage<T>& message) {
        StartTask(world.scene, id, message);
    });
}

void AddTasksToServer(ServerWorld& world)
{
    AllowTask<GrabTask>(world);
    AllowTask<TakeTask>(world);
    AllowTask<WearTask>(world);
    AllowTask<WearOwnTask>(world);
    AllowTask<DropTask>(world);
    AllowTask<StowTask>(world);
    AllowTask<EquipTask>(world);
    AllowTask<CraftTask>(world);
    AllowTask<EatTask>(world);
    AllowTask<DrinkTask>(world);
    AllowTask<BuildTask>(world);
    AllowTask<TakeApartTask>(world);
    AllowTask<PickUpTask>(world);
    AllowTask<PutDownTask>(world);
    AllowTask<PushTask>(world);
    world.server.On<StopTaskMessage>([&world](vox::ClientId id, const StopTaskMessage&) { StopTask(world.scene, id); });

    world.scene.AddSystem("UpdateCurrentTasks", [&world](vox::Scene& scene, float seconds) { UpdateCurrentTasks(scene, world.server, seconds); });
}
