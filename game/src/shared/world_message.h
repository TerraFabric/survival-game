#pragma once
#include "message.h"
#include "squares.h"
#include <entt/entt.hpp>
#include <set>
#include <unordered_map>

// Copies the part of the server's world that is around a player to his game, and only what he doesn't know yet.

class WorldWriter {
public:
    using Known = std::unordered_map<entt::entity, unsigned>; // what a client has, and which version of it

    void update(const entt::registry& registry); // once before writing, when something changed
    // Everything in these squares, and the player himself.
    void write(Message& message, const entt::registry& registry, entt::entity player, const std::set<Square>& squares, Known& known) const;

private:
    struct Entry {
        Bytes bytes;
        unsigned version = 0; // a new one each time that the bytes change
    };
    std::unordered_map<entt::entity, Entry> entries;
    unsigned newest = 0;
};

// On a client's entity: which one it is on the server. An entity has another number in each registry.
struct ServerId {
    entt::entity id;
};

class WorldCopy {
public:
    explicit WorldCopy(entt::registry& registry) : registry(registry) {}
    void read(Message& message); // makes our registry the same as what is around us on the server
    entt::entity find(entt::entity serverId) const; // ours, or null

private:
    entt::entity findOrMake(entt::entity serverId);

    entt::registry& registry;
    std::unordered_map<entt::entity, entt::entity> ours; // from the server's to ours
};
