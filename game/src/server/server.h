#pragma once
#include "shared/commands.h"
#include <entt/entt.hpp>
#include <vector>

// Runs the world, and decides what happens. It knows nothing about the window, the keyboard or how things look.
// For now it works on the client's own registry. When there is a network, it gets its own and sends the changes.
class Server {
public:
    explicit Server(entt::registry& registry); // puts the map in it
    entt::entity addPlayer();

    // From the players. Nothing happens before the next tick.
    void setControls(entt::entity player, Controls controls);
    void ask(entt::entity player, ItemAction action);

    void tick(); // moves the world forward by tickSeconds

private:
    struct Request {
        entt::entity player;
        ItemAction action;
    };
    void perform(const Request& request);

    entt::registry& registry;
    std::vector<Request> requests;
};
