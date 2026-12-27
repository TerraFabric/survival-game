#pragma once
#include "server.h"
#include <engine/network/network.h>
#include <memory>

// Runs a server inside this game, for the player at this computer and for those who join over the network.
class Host {
public:
    Host();                  // alone, so no port is opened
    explicit Host(int port); // others can join
    void update(float seconds);

    // For the player at this computer.
    void receive(const Message& message);
    std::vector<Message> takeMessages();

private:
    void deliver();

    Server server;
    std::unique_ptr<Network> network; // null when alone
    std::vector<Message> forUs;
    float waiting = 0; // seconds that passed, but were too few for a tick
};
