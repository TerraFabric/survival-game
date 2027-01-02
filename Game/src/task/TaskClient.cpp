#include "task/TaskClient.h"

#include "building/DoorClient.h"
#include "items/ItemClient.h"
#include "player/PlayerClient.h"
#include "needs/Needs.h"
#include "notice/NoticeClient.h"
#include "skills/Skills.h"
#include "storage/Carry.h"
#include "storage/Storage.h"

#include <vox/network/Client.h>
#include <vox/physics/Pathfinding.h>

#include <utility>

// Where he stops: this much closer than he has to be, because on the server he is always a little behind.
static constexpr float stopMargin = 0.5f;
static constexpr float cornerDistance = 0.15f; // this close to a corner he goes on to the next one. In one tick he walks 0.2
static constexpr float newPathSeconds = 0.5f;  // then he looks again, someone may have built a wall in the way

static glm::vec2 GetFlatWay(glm::vec3 from, glm::vec3 to)
{
    return {to.x - from.x, to.z - from.z};
}

// What our player reads. Empty: nothing, because everything went well.
static std::string GetText(TaskResult result)
{
    switch (result)
    {
    case TaskResult::Done: return "";
    case TaskResult::Partly: return "No room for all of them";
    case TaskResult::NoRoom: return "No room";
    case TaskResult::Gone: return "Someone took it";
    case TaskResult::TooHeavy: return "Too heavy, I can only push it";
    case TaskResult::Missing: return "Something is missing";
    case TaskResult::NotPossible: return "I can't do that";
    }
    return "";
}

// Only when he walks by himself. With the keys a closed door stops him.
static void OpenDoorOnWay(vox::Scene& scene, WalkToTask& task, glm::vec3 position)
{
    const vox::Entity wall = FindClosedDoorOnWay(scene, position, task.corners);
    if (!wall.IsValid()) return;
    const vox::NetworkId id = wall.Get<vox::Networked>().id;
    if (id != task.askedDoor) AskForDoor(scene, wall, true);
    task.askedDoor = id;
}

// Walks as if someone pressed the keys, so the prediction and the server don't notice a difference.
static TaskState UpdateTask(vox::Scene& scene, vox::Entity player, WalkToTask& task, float seconds)
{
    const vox::Entity target = FindThing(scene, task.target);
    if (!target.IsValid() && !task.place)
    {
        ShowNotice(scene, GetText(TaskResult::Gone));
        return TaskState::Failed;
    }
    const glm::vec3 position = player.Get<Prediction>().movement.position;
    const glm::vec3 goal = task.place ? *task.place : target.GetWorldPosition();
    const float stopDistance = task.place ? task.stopDistance : GetReachOf(target) - stopMargin;

    task.untilNewPath -= seconds;
    if (task.untilNewPath <= 0)
    {
        task.untilNewPath = newPathSeconds;
        task.askedDoor = 0; // he asks again if it is still closed
        task.corners = vox::FindPath(scene, {.from = position, .to = goal, .radius = playerRadius, .height = playerHeight, .stopDistance = stopDistance, .canPass = [](vox::Entity thing) { return thing.Has<ClosedDoor>(); }});
        if (task.corners.empty())
        {
            ShowNotice(scene, "I can't get there");
            return TaskState::Failed;
        }
    }

    while (!task.corners.empty() && glm::length(GetFlatWay(position, task.corners.front())) <= cornerDistance)
        task.corners.erase(task.corners.begin());
    if (task.corners.empty()) return TaskState::Done; // the last one is close enough

    OpenDoorOnWay(scene, task, position);
    player.Get<PlayerIntent>().direction = glm::normalize(GetFlatWay(position, task.corners.front()));
    return TaskState::Running;
}

static TaskState UpdateTask(vox::Scene& scene, vox::Entity, OpenTask& task, float)
{
    ShowContainer(scene, task.container);
    return TaskState::Done;
}

static TaskState UpdateTask(vox::Scene& scene, vox::Entity, DoorTask& task, float)
{
    const vox::Entity wall = FindThing(scene, task.wall);
    return wall.IsValid() && AskForDoor(scene, wall, task.isOpen) ? TaskState::Done : TaskState::Failed;
}

// All others: the server does them. We ask once, and wait until ReceiveTaskEnded changes the state.
template <typename T>
static TaskState UpdateTask(vox::Scene& scene, vox::Entity player, T& task, float seconds)
{
    auto& queue = player.Get<TaskQueue>();
    queue.secondsPassed += seconds;
    if (queue.state != TaskState::New) return queue.state;

    queue.seconds = GetSeconds(scene, scene.Get<Skills>(), scene.Get<Moods>(), task);
    queue.secondsPassed = 0;
    scene.Get<vox::Client>().Send(StartTaskMessage<T>{++queue.lastRequest, task});
    return TaskState::Running;
}

static void ReceiveTaskEnded(vox::Scene& scene, const TaskEndedMessage& message)
{
    for (auto [entity, queue] : scene.Each<TaskQueue>()) // only our player
    {
        if (message.request != queue.lastRequest || queue.state != TaskState::Running) continue; // he does something else by now

        const bool done = message.result == TaskResult::Done || message.result == TaskResult::Partly;
        queue.state = done ? TaskState::Done : TaskState::Failed;
        ShowNotice(scene, GetText(message.result));
    }
}

// The next one starts from zero.
static void ResetState(TaskQueue& queue)
{
    queue.state = TaskState::New;
    queue.seconds = 0;
}

static void DropTasks(vox::Scene& scene, TaskQueue& queue)
{
    if (queue.state == TaskState::Running) scene.Get<vox::Client>().Send(StopTaskMessage{});
    queue.tasks.clear();
    ResetState(queue);
}

void ReplaceTasks(vox::Scene& scene, std::deque<Task> tasks)
{
    LetGoOfPushed(scene); // he needs his hands for something else
    for (auto [entity, queue] : scene.Each<TaskQueue>()) // only our player
    {
        DropTasks(scene, queue);
        queue.tasks = std::move(tasks);
    }
}

void UpdateTasks(vox::Scene& scene, float seconds)
{
    for (auto [entity, queue, intent] : scene.Each<TaskQueue, PlayerIntent>())
    {
        if (intent.direction != glm::vec2(0)) DropTasks(scene, queue); // he walks with the keys
        if (queue.tasks.empty()) continue;

        // Calls the UpdateTask that fits what is in the first one.
        const vox::Entity player = entity;
        queue.state = std::visit([&](auto& task) { return UpdateTask(scene, player, task, seconds); }, queue.tasks.front());

        if (queue.state == TaskState::Failed) DropTasks(scene, queue);
        if (queue.state == TaskState::Done)
        {
            queue.tasks.pop_front();
            ResetState(queue);
        }
    }
}

void AddTasksToClient(vox::Scene& scene)
{
    // UpdateTasks is in AddPlayersToClient, because it belongs between two systems of the player.
    scene.Get<vox::Client>().On<TaskEndedMessage>([&scene](const TaskEndedMessage& message) { ReceiveTaskEnded(scene, message); });
}
