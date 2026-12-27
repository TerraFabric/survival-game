#pragma once
#include "auto_walk.h"
#include "prediction.h"
#include <engine/scene/behavior.h>

class Connection;

// On our own player: turns the keys into a Command, moves him with it, and sends it to the server.
// Add PlayerLook to him first, because this asks it where he looks.
class PlayerMovement : public Behavior {
public:
    explicit PlayerMovement(Connection& connection) : connection(connection) {}
    void correct(unsigned lastDone, const PlayerState& state); // the server's answer, see Prediction

private:
    void update(float seconds) override;

    Connection& connection;
    AutoWalk autoWalk;
    Prediction prediction;
};
