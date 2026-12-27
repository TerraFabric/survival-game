#pragma once
#include "message.h"
#include <entt/entt.hpp>
#include <unordered_map>

// Copies the server's world to the clients. Everything is sent each time something changes, which is simple
// and fine for a small map. A big one will need to send only what is new.

void writeWorld(Message& message, entt::registry& registry);

// On a client's entity: which one it is on the server. An entity has another number in each registry.
struct ServerId {
    entt::entity id;
};

class WorldCopy {
public:
    explicit WorldCopy(entt::registry& registry) : registry(registry) {}
    void read(Message& message);               // makes our registry the same as the server's
    entt::entity find(entt::entity serverId) const; // ours, or null

private:
    entt::entity findOrMake(entt::entity serverId);

    entt::registry& registry;
    std::unordered_map<entt::entity, entt::entity> ours; // from the server's to ours
};
