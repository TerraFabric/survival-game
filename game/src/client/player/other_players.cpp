#include "other_players.h"
#include <algorithm>
#include <glm/gtc/constants.hpp>

void addMoment(entt::registry& registry, entt::entity player, double time, const PlayerState& state) {
    Seen& seen = registry.get_or_emplace<Seen>(player);
    if (seen.moments.empty() || time > seen.moments.back().time) seen.moments.push_back({time, state});
}

static PlayerState between(const PlayerState& from, const PlayerState& to, float amount) {
    PlayerState state = to;
    state.position = glm::mix(from.position, to.position, amount);
    const float half = glm::pi<float>();
    float turn = glm::mod(to.angle - from.angle + half, 2 * half) - half; // the short way around
    state.angle = from.angle + turn * amount;
    if (to.vaulting) state.vault.time = glm::mix(from.vaulting ? from.vault.time : 0.0f, to.vault.time, amount);
    if (to.attacking && from.attacking && from.attack.time < to.attack.time) state.attack.time = glm::mix(from.attack.time, to.attack.time, amount);
    return state;
}

void showOtherPlayers(entt::registry& registry, float seconds) {
    const double delay = 0.1;
    for (auto [player, seen] : registry.view<Seen>().each()) {
        std::deque<Seen::Moment>& moments = seen.moments;
        double newest = moments.back().time;

        // Go on at normal speed, and only drift slowly to where we should be. Messages don't arrive evenly.
        double left = newest - delay - (seen.shown + seconds);
        seen.shown += seconds;
        seen.shown += glm::abs(left) > 0.5 ? left : left * std::min(1.0, 2.0 * seconds);
        seen.shown = std::min(seen.shown, newest);

        while (moments.size() >= 2 && moments[1].time <= seen.shown) moments.pop_front();
        if (moments.size() == 1 || seen.shown <= moments[0].time) {
            setState(registry, player, moments[0].state);
        } else {
            double amount = (seen.shown - moments[0].time) / (moments[1].time - moments[0].time);
            setState(registry, player, between(moments[0].state, moments[1].state, float(amount)));
        }
    }
}
