#pragma once
#include "shared/player.h"
#include <deque>

// On the players that others control: what the server told us about them lately.
struct Seen {
    struct Moment {
        double time; // on the clock of that player
        PlayerState state;
    };
    std::deque<Moment> moments;
    double shown = 0; // the time that we draw right now
};

void addMoment(entt::registry& registry, entt::entity player, double time, const PlayerState& state);

// We hear from them only 20 times per second, so draw them a tenth of a second in the past.
// Then there is almost always a moment before and one after it, and we draw them in between.
void showOtherPlayers(entt::registry& registry, float seconds);
