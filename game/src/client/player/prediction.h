#pragma once
#include "shared/player.h"
#include <deque>

class Connection;

// Moves the player we control right away, without waiting for the server. This is called prediction.
// The server does the same with the commands we send. When it ends up somewhere else, it is right and we follow.
class Prediction {
public:
    void update(entt::registry& registry, entt::entity player, const Command& now, Connection& connection); // every frame
    // The server's answer: where he was after this command.
    void correct(entt::registry& registry, entt::entity player, unsigned lastDone, const PlayerState& state);

private:
    void finish(entt::registry& registry, entt::entity player, Connection& connection);

    PlayerState start{};  // before the current command
    bool started = false;
    Command current;      // grows every frame, until the keys change or it is as long as a tick
    unsigned number = 0;  // of the last finished command
    std::deque<Command> unanswered; // finished, but not carried out by the server yet, as far as we know
};
