#include "player_action.h"
#include "shared/building.h"
#include "shared/day.h"
#include "shared/needs.h"

// Goes on until he is no longer tired. The needs do the rest, because sleeping is one of their situations.
class SleepAction : public PlayerAction {
    bool isThere(const entt::registry& registry, const Doing& doing) const override {
        return stillHas<Building>(registry, doing.task.target) && typeOf(registry.get<Building>(doing.task.target).id).bed;
    }
    std::string problem(const entt::registry& registry, const Doing& doing, const std::vector<entt::entity>&) const override {
        return sleepProblem(registry, doing.player, doing.task.target);
    }
    float seconds(const entt::registry&, const Doing&) const override { return 60; } // and then again
    Outcome finish(entt::registry&, const Doing&) const override { return {.worldChanged = false, .again = true}; }
};

const PlayerAction& sleepAction() {
    static const SleepAction action;
    return action;
}
