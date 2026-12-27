#pragma once
#include "server.h"
#include <engine/network/network.h>
#include <map>
#include <memory>
#include <string>

// Runs a server inside this game, for the player at this computer and for those who join over the network.
class Host {
public:
    // The ID and name are of the player at this computer.
    Host(const std::string& id, const std::string& name);                                       // alone, so no port is opened
    Host(const std::string& id, const std::string& name, int port, const std::string& password); // others can join. An empty password lets everyone in
    void update(float seconds);

    // For the player at this computer.
    void receive(const Message& message);
    std::vector<Message> takeMessages();

private:
    void handle(NetworkEvent& event);
    void letIn(int peer, Message hello);
    void sendAway(int peer, Goodbye reason);
    void deliver();

    Server server;
    std::unique_ptr<Network> network; // null when alone
    std::string password;
    std::map<int, float> strangers; // connected, but not in the game yet, and for how many seconds
    std::vector<Message> forUs;
    float waiting = 0; // seconds that passed, but were too few for a tick
};
