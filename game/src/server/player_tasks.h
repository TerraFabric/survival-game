#pragma once
#include "shared/commands.h"
#include <deque>
#include <entt/entt.hpp>
#include <glm/glm.hpp>
#include <string>
#include <vector>

// On each player on the server: what he does now, and what comes after it.
// It does what is the same for all actions: the waiting list, walking there, grabbing what it needs, and waiting until
// the time is over. The rules of each action are in its PlayerAction. The step he is in now is his Task, which everyone sees.
// It has its own update instead of being a Behavior, because the server moves in ticks and has no keyboard and no particles.
class PlayerTasks {
public:
    PlayerTasks(entt::registry& registry, entt::entity player) : registry(registry), player(player) {}

    void add(const Task& task) { plan({task}); } // at the end of the waiting list
    void add(const ItemAction& action);
    void stopAll();
    void update(); // every tick
    bool isWorkingHard() const; // right now, and not while he walks there or grabs something
    int waiting() const { return int(jobs.size()); }

    // What happened that others have to know. The server sends the messages about it.
    struct News {
        std::vector<std::string> texts{};       // for his screen
        std::vector<entt::entity> arrivedAt{};  // his own game opens these
        bool newSkills = false;                 // or what he knows, or his needs
        bool worldChanged = false;
    };
    News takeNews(); // since the last time

private:
    struct Job {
        Task task;
        ItemAction move{}; // only for Task::Move and Task::Place
    };

    bool isAlreadyThere(const ItemAction& action) const;
    std::string problemAt(const Task& task, glm::vec3 position);
    void plan(const Job& job);
    void startNext();
    void startTask(const Task& wanted);
    void nextStep(Task task);
    void continueTask();
    void finishTask(const Task& task);
    void wearTools(const Task& task);
    void say(const std::string& text);

    entt::registry& registry;
    entt::entity player;
    std::deque<Job> jobs; // what he does after the current Task
    ItemAction move{};    // what the current Task does, if it is a Move or Place
    News news;
};
