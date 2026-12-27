#include "player_action.h"
#include "server/accidents.h"
#include "shared/plants.h"
#include <engine/scene/components.h>

// Takes what is on a plant. The plant stays, and grows new ones.
class PickAction : public PlayerAction {
    bool isThere(const entt::registry& registry, const Doing& doing) const override { return stillHas<Plant, Transform>(registry, doing.task.target); }
    std::string problem(const entt::registry& registry, const Doing& doing, const std::vector<entt::entity>&) const override {
        return pickProblem(registry, doing.player, doing.task.target);
    }
    float seconds(const entt::registry& registry, const Doing& doing) const override { return typeOf(registry.get<Plant>(doing.task.target).id).seconds; }
    Outcome finish(entt::registry& registry, const Doing& doing) const override {
        pick(registry, doing.player, doing.task.target);
        riskAccident(registry, doing.player, typeOf(registry.get<Plant>(doing.task.target).id).accidents);
        return {};
    }
};

const PlayerAction& pickAction() {
    static const PickAction action;
    return action;
}
