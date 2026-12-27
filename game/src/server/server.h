#pragma once
#include "saved_player.h"
#include "shared/commands.h"
#include "shared/items.h"
#include "shared/message.h"
#include "shared/skills.h"
#include <deque>
#include <entt/entt.hpp>
#include <map>
#include <optional>
#include <vector>

// Runs the world, and decides what happens. It has its own registry, that nobody else can see.
// Everything goes in and out as messages, so it makes no difference whether a client is on this computer.
class Server {
public:
    Server(); // builds the map

    // A client is a number that the caller picks.
    // The ID says who it is, see client/network/player_id.h. Nobody but the server may learn it.
    // Returns why he can't join, or nothing if he is in.
    std::optional<Goodbye> join(int client, const std::string& id, const std::string& name);
    void leave(int client);
    std::optional<int> clientOf(const std::string& id) const; // if he is playing now
    float silence(int client) const; // seconds since we heard from him. A running game sends something all the time
    bool receive(int client, Message message); // false if no real game would send this
    void tick(); // moves the world forward by tickSeconds

    struct Letter {
        int client;
        Message message;
        bool important; // it has to arrive
    };
    std::vector<Letter> takeLetters(); // what the clients have to be told since the last time

private:
    struct Numbered {
        unsigned number;
        Command command;
    };
    struct Job {
        Task task;
        ItemAction move{}; // only for Task::Move
    };
    struct Client {
        entt::entity player;
        std::string id;
        std::deque<Job> jobs{}; // what he does after the current Task
        ItemAction move{};      // what the current Task does, if it is a Move
        std::deque<Numbered> waiting; // commands that are not carried out yet
        unsigned lastReceived = 0, lastDone = 0;
        bool newSkills = true; // or something new that he knows, since we last told him
        int messages = 0;  // since the last tick
        float silence = 0; // seconds since the last one
        double time = 0;   // the seconds of all commands so far
        float allowed = 0; // seconds that he may still move, so nobody gets faster by sending more commands
    };

    bool receiveCommands(Client& client, Message& message);
    bool isAlreadyThere(const ItemAction& action) const;
    std::string moveProblem(entt::entity player, const ItemAction& action) const;
    int moveCount(entt::entity player, const ItemAction& action) const;
    void moveItem(entt::entity player, const ItemAction& action);
    void gain(Client& client, SkillId skill, float experience);
    void build(entt::entity player, const BuildAction& action);
    std::string goneProblem(const Client& client, const Task& task) const;
    std::string taskProblem(const Client& client, const std::vector<entt::entity>& usable, const Task& task) const;
    std::string problemAt(const Client& client, const Task& task, glm::vec3 position);
    entt::entity tooFarFrom(const Client& client, const Task& task) const;
    float workSeconds(const Client& client, const Task& task) const;
    void plan(Client& client, const Job& job); // at the end of the waiting list
    void stopAll(Client& client);
    void startNext(Client& client);
    void startTask(Client& client, const Task& wanted);
    void nextStep(Client& client, Task task);
    void continueTask(Client& client);
    void finishTask(Client& client, const Task& task);
    void chop(Client& client, entt::entity target);
    void moveFallingTrees();
    void send(const Client& client, const Message& message);
    void say(const Client& client, const std::string& text); // shows it on his screen
    void sendWorld();
    void sendSkills();
    void sendMoves();

    entt::registry registry;
    std::map<int, Client> clients;
    std::map<std::string, SavedPlayer> people; // everyone who ever joined, by ID, as they were when they last left
    std::vector<Letter> letters;
    int ticks = 0;
    bool changed = false; // something other than where the players are
};
