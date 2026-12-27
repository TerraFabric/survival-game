#include "player_action.h"
#include "server/accidents.h"
#include "server/falling_trees.h"
#include "shared/trees.h"
#include <engine/scene/components.h>

// One hit with an axe. It goes on until the tree falls.
class ChopAction : public PlayerAction {
    bool isThere(const entt::registry& registry, const Doing& doing) const override { return stillHas<Tree>(registry, doing.task.target); }
    std::string problem(const entt::registry& registry, const Doing& doing, const std::vector<entt::entity>& usable) const override {
        return chopProblem(registry, doing.player, usable, doing.task.target);
    }
    float seconds(const entt::registry& registry, const Doing& doing) const override {
        return chopSeconds(registry, doing.player, typeOf(registry.get<Tree>(doing.task.target).id));
    }
    Needs needs(const entt::registry& registry, const std::vector<entt::entity>&, const Task& task) const override {
        return {typeOf(registry.get<Tree>(task.target).id).tools};
    }
    bool isHardWork() const override { return true; }
    Outcome finish(entt::registry& registry, const Doing& doing) const override {
        Tree& tree = registry.get<Tree>(doing.task.target);
        const TreeType& type = typeOf(tree.id);
        tree.direction = registry.get<Transform>(doing.player).angles.y; // he looks at it
        ++tree.hits;
        riskAccident(registry, doing.player, type.accidents, type.skill);

        Outcome outcome{.learned = {{type.skill, type.hitExperience}}};
        if (type.alsoTrains && registry.get<Skills>(doing.player)[*type.alsoTrains].level < type.alsoBelow)
            outcome.learned.push_back({*type.alsoTrains, type.alsoExperience});
        if (tree.hits < type.hits) {
            outcome.again = true;
            return outcome;
        }
        outcome.learned.push_back({type.skill, type.felledExperience});
        startFalling(registry, doing.task.target);
        return outcome;
    }
};

const PlayerAction& chopAction() {
    static const ChopAction action;
    return action;
}
