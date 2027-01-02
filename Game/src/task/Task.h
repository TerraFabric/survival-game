#pragma once

#include "items/ItemPlaces.h"

#include <vox/network/Replication.h>

#include <glm/glm.hpp>

#include <vector>
#include <deque>
#include <variant>
#include <vector>

class ServerWorld;
struct Moods;
struct Skills;

// How a task gets done. The game of the player has the whole queue, the server only knows the one of now:
//
//     CLIENT, TaskClient.cpp                       SERVER, TaskServer.cpp
//     ReplaceTasks: fills the TaskQueue
//     UpdateTasks: does the first one.
//       WalkToTask, OpenTask and DoorTask are done
//       here, the others are asked for with a
//       StartTaskMessage               ------->    StartTask: CurrentTask, the time runs
//                                                  UpdateCurrentTasks: at the end it checks if
//     on to the next one, or all are   <-------      it is allowed, does it and answers with a
//       dropped     

// To an item on the ground, to furniture, or just to a place.
struct WalkToTask
{
    vox::NetworkId target = 0;
    std::vector<glm::vec3> corners; // still to wal, the next one first
    float untilNewPath = 0;         // seconds
    vox::NetworkId askedDoor = 0;   // the closed one in his way that the server should open, so he doesn't ask in every frame
    std::optional<glm::vec3> place; // instead of the target
    float stopDistance = 1.5f;      // only for a place: in units, so close is enough
};

// He looks into furniture or a backpack on the ground: the inventory opens. Only in the game, the server sends what is inside anyway.
struct OpenTask
{
    vox::NetworkId container = 0;
};

// He opens or closes the door in this wall. Also only in the game: it takes no time, and the server gets a SetDoorMessage.
struct DoorTask
{
    vox::NetworkId wall = 0;
    bool isOpen = false; // what it should be
};

struct GrabTask
{
    static constexpr const char* name = "GrabTask";
    static constexpr float seconds = 0.5f;

    vox::NetworkId item = 0;
    int count = 1;                      // how many of the pile
    std::optional<ContainerPlace> into; // None: wherever he has room
    void Fields(auto& fields) { fields(item, count, into); }
};

// The same out of a container in the world.
struct TakeTask
{
    static constexpr const char* name = "TakeTask";
    static constexpr float seconds = GrabTask::seconds;

    ItemPlace item;
    int count = 1; // how many of the pile
    void Fields(auto& fields) { fields(item, count); }
};

// Clothes or a backpack from the ground.
struct WearTask
{
    static constexpr const char* name = "WearTask";
    static constexpr float seconds = 1.5f;

    vox::NetworkId item = 0;
    void Fields(auto& fields) { fields(item); }
};

// The same for one in a container, such as his backpack.
struct WearOwnTask
{
    static constexpr const char* name = "WearOwnTask";
    static constexpr float seconds = WearTask::seconds;

    ItemPlace item;
    void Fields(auto& fields) { fields(item); }
};

// Something from his hands or a container goes to the ground at his feet. What he wears too, with everything that is inside.
struct DropTask
{
    static constexpr const char* name = "DropTask";
    static constexpr float seconds = 0.3f;
    static constexpr float secondsToTakeOff = WearTask::seconds; // for what he wears

    ItemPlace item;
    int count = 1; // how many of the pile
    void Fields(auto& fields) { fields(item, count); }
};

inline constexpr float secondsFromBackpack = 1.5f; // he has to take it off to look for something

// Something from his hands or a container goes into another container, as many of the pile as fit.
struct StowTask
{
    static constexpr const char* name = "StowTask";
    static constexpr float seconds = 0.5f;

    ItemPlace item;
    ContainerPlace to;
    void Fields(auto& fields) { fields(item, to); }
};

// A tool goes from a container into his hands, which have to be free.
struct EquipTask
{
    static constexpr const char* name = "EquipTask";
    static constexpr float seconds = 0.5f;

    ItemPlace item;
    void Fields(auto& fields) { fields(item); }
};

// He makes something out of what he has and what is near. A tool for it has to be in his hands.
struct CraftTask
{
    static constexpr const char* name = "CraftTask";

    std::uint16_t recipe = 0; // its place in Recipes
    void Fields(auto& fields) { fields(recipe); }
};

// He eats or drinks one of it. It can stay where it is: what he has, in a container near him, or on the ground.
struct EatTask
{
    static constexpr const char* name = "EatTask";

    ItemPlace item;            // on the ground only its type counts
    vox::NetworkId ground = 0; // 0: it isn't there
    void Fields(auto& fields) { fields(item, ground); }
};

// He drinks out of furniture such as a well.
struct DrinkTask
{
    static constexpr const char* name = "DrinkTask";

    vox::NetworkId source = 0;
    void Fields(auto& fields) { fields(source); }
};

// He builds what a blueprint shows, out of what he has and what lies around it.
struct BuildTask
{
    static constexpr const char* name = "BuildTask";

    vox::NetworkId blueprint = 0;
    void Fields(auto& fields) { fields(blueprint); }
};

// He takes apart a building, or only the window or door in it.
struct TakeApartTask
{
    static constexpr const char* name = "TakeApartTask";

    vox::NetworkId building = 0;
    std::uint16_t type = 0; // what he saw there, see GetTypeToTakeApart. Or two players who take the same door would also take the wall
    void Fields(auto& fields) { fields(building, type); }
};

// He takes furniture into his hands, with everything that is inside. See Carry.h
struct PickUpTask
{
    static constexpr const char* name = "PickUpTask";

    vox::NetworkId furniture = 0;
    void Fields(auto& fields) { fields(furniture); }
};

// He takes hold of furniture and pushes it over the ground, until he lets go.
struct PushTask
{
    static constexpr const char* name = "PushTask";
    static constexpr float seconds = 0.5f;

    vox::NetworkId furniture = 0;
    void Fields(auto& fields) { fields(furniture); }
};

// The furniture that he carries stands there then.
struct PutDownTask
{
    static constexpr const char* name = "PutDownTask";
    static constexpr float seconds = 1;

    glm::vec2 position{0}; // of its middle, x and z in the world
    float angle = 0;       // around y, in radians
    void Fields(auto& fields) { fields(position, angle); }
};

// How long a task of the server takes. The server decides with it, and the game draws the progress.
template <typename T>
float GetSeconds(const T&)
{
    return T::seconds;
}

inline float GetSeconds(const DropTask& task)
{
    return task.item.IsWorn() ? DropTask::secondsToTakeOff : DropTask::seconds;
}

inline float GetSeconds(const StowTask& task)
{
    if (task.item.IsWorn()) return DropTask::secondsToTakeOff;
    return task.item.worn == WearSlot::Back ? secondsFromBackpack : StowTask::seconds;
}

inline float GetSeconds(const EquipTask& task)
{
    return task.item.worn == WearSlot::Back ? secondsFromBackpack : EquipTask::seconds;
}

// The same for all tasks, with the skills and moods of the player: most of them don't need these.
template <typename T>
float GetSeconds(vox::Scene&, const Skills&, const Moods&, const T& task)
{
    return GetSeconds(task);
}

float GetSeconds(vox::Scene& scene, const Skills& skills, const Moods& moods, const CraftTask& task); // the recipe, his level and how he feels say it, see Recipes.cpp
float GetSeconds(vox::Scene& scene, const Skills& skills, const Moods& moods, const EatTask& task);   // items.json says it, see ItemPlaces.cpp
float GetSeconds(vox::Scene& scene, const Skills& skills, const Moods& moods, const DrinkTask& task); // storages.json says it, see Storage.cpp
float GetSeconds(vox::Scene& scene, const Skills& skills, const Moods& moods, const BuildTask& task); // buildings.json says it, see Building.cpp
float GetSeconds(vox::Scene& scene, const Skills& skills, const Moods& moods, const TakeApartTask& task); // the same
float GetSeconds(vox::Scene& scene, const Skills& skills, const Moods& moods, const PickUpTask& task); // storages.json says it, see Carry.cpp

// Exactly one of these. A new king of task is a struct, a place in this list, and an UpdateTask in TaskClient.cpp
using Task = std::variant<
    WalkToTask,
    OpenTask,
    DoorTask,
    GrabTask,
    TakeTask,
    WearTask,
    WearOwnTask,
    DropTask,
    StowTask,
    EquipTask,
    CraftTask,
    EatTask,
    DrinkTask,
    BuildTask,
    TakeApartTask,
    PickUpTask,
    PutDownTask,
    PushTask
>;

using ServerTask = std::variant<
    GrabTask,
    TakeTask,
    WearTask,
    WearOwnTask,
    DropTask,
    StowTask,
    EquipTask,
    CraftTask,
    EatTask,
    DrinkTask,
    BuildTask,
    TakeApartTask,
    PickUpTask,
    PutDownTask,
    PushTask
>;

// How a task of the server ended
enum class TaskResult
{
    Done,
    Partly,         // a part of the pile had no room
    NoRoom,
    Gone,           // someone else took it
    TooHeavy,       // to pick it up
    Missing,        // a material that was there isn't anymore
    NotPossible     // too far away, or his game asked for something wrong
};

enum class TaskState
{
    New,
    Running,
    Done,
    Failed
};

// Component, only on our own player
struct TaskQueue
{
    std::deque<Task> tasks;
    TaskState state = TaskState::New;
    std::uint32_t lastRequest = 0;
    float seconds = 0;       // how long the server needs for the first one. 0: it isn't for the server, or not asked for yet
    float secondsPassed = 0; // since we asked
};

// Component, on the server: what a player is doing now
struct CurrentTask
{
    ServerTask task;
    std::uint32_t request = 0;
    float secondsLeft = 0;
};

// From the game to the server. It replaces what he was doing.
template<typename T>
struct StartTaskMessage
{
    static constexpr const char* name = T::name;
    std::uint32_t request = 0;
    T task;
    void Fields(auto& fields) { fields(request, task); }
};

// From the game to the server: he does something else.
struct StopTaskMessage
{
    static constexpr const char* name = "StopTaskMessage";
    void Fields(auto&) {}
};

// From the server to the player.
struct TaskEndedMessage
{
    static constexpr const char* name = "TaskEndedMessage";
    std::uint32_t request = 0;
    TaskResult result = TaskResult::Done;
    void Fields(auto& fields) { fields(request, result); }
};

void AddTasksToServer(ServerWorld& world);
void AddTasksToClient(vox::Scene& scene); // the scene needs a vox::Client
void AddTaskProgress(vox::Scene& scene);  // a bar above our player. After the camera, it follows him on the screen
