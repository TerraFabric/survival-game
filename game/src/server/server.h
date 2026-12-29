#pragma once
#include "player_tasks.h"
#include "world_squares.h"
#include "shared/commands.h"
#include "shared/day.h"
#include "shared/items.h"
#include "shared/message.h"
#include "shared/needs.h"
#include "shared/skills.h"
#include "shared/world_message.h"
#include <deque>
#include <entt/entt.hpp>
#include <map>
#include <optional>
#include <vector>

// Runs the world, and decides what happens. It has its own registry, that nobody else can see.
// Only the squares around the players are in there. The rest of the world waits as text, see WorldSquares.
// Everything goes in and out as messages, so it makes no difference whether a client is on this computer.
// What a player does that takes time is in his PlayerTasks.
class Server {
public:
    explicit Server(const std::string& file = ""); // the text of a saved world. Without it, a new one. Throws if it is broken
    std::string save() const; // the text for a file, also with who is playing now

    // A client is a number that the caller picks.
    // The ID says who it is, see client/network/player_id.h. Nobody but the server may learn it.
    // Only who runs the world can use the debug window.
    // Returns why he can't join, or nothing if he is in.
    std::optional<Goodbye> join(int client, const std::string& id, bool runsWorld = false);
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
    struct Client {
        entt::entity player;
        std::string id;
        bool runsWorld = false;
        std::set<Square> squares;   // around him. These are loaded, and he knows what is in them
        WorldWriter::Known known{}; // what he has of it
        std::deque<Numbered> waiting; // commands that are not carried out yet
        unsigned lastReceived = 0, lastDone = 0;
        bool newSkills = true; // or what he knows, or his needs, since we last told him
        float standing = 0; // the height where he last had ground below his feet
        int fallsOff = -1;  // the number of the building he stood on there
        int hits = 0;      // that we saw in his Health
        int messages = 0;  // since the last tick
        float silence = 0; // seconds since the last one
        double time = 0;   // the seconds of all commands so far
        float allowed = 0; // seconds that he may still move, so nobody gets faster by sending more commands
    };

    explicit Server(SavedWorld world);
    void updateSquares();
    void debug(Client& client, const DebugAction& action);
    bool receiveCommands(Client& client, Message& message);
    bool gain(Client& client, SkillId skill, float experience); // true if he reached a new level
    bool trainByWalking(Client& client, const Command& command, float walked); // the same
    void build(entt::entity player, const BuildAction& action);
    bool moveDoorNow(const Client& client, const Task& task); // false if it has to wait, such as when he has to walk there first
    void openDoorAhead(entt::entity player, glm::vec2 way);   // for who walks to a Task
    void checkFall(Client& client); // after each step
    PlayerTasks& tasksOf(const Client& client);
    Situation situationOf(const Client& client);
    bool hit(Client& client); // when his swing lands. True if he reached a new level
    bool passBody(Client& client, float seconds); // his needs, his wounds, and maybe his death. True if his own game has to know at once
    void tellNews(Client& client); // what happened in his PlayerTasks
    void say(const Client& client, const std::string& text);
    void send(const Client& client, const Message& message);
    void sendWorld();
    void sendSkills();
    void sendMoves();

    entt::registry registry;
    WorldSquares squares;
    WorldWriter writer;
    std::map<int, Client> clients;
    People people; // as they were when they last left
    std::vector<Letter> letters;
    int ticks = 0;
    double days = firstMorning; // since midnight before the first day
    bool changed = false; // something other than where the players are
};
