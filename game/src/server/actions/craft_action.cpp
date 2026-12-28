#include "player_action.h"
#include "server/accidents.h"
#include "shared/building.h"
#include "shared/crafting.h"
#include "shared/items.h"

// Makes something from a recipe, by hand or at a station.
class CraftAction : public PlayerAction {
    static const Recipe& recipeOf(const Task& task) { return allRecipes()[task.recipe]; }

    bool isThere(const entt::registry&, const Doing&) const override { return true; } // the station is part of the problem below
    std::string problem(const entt::registry& registry, const Doing& doing, const std::vector<entt::entity>& usable) const override {
        return craftProblem(registry, doing.player, usable, recipeOf(doing.task));
    }
    float seconds(const entt::registry& registry, const Doing& doing) const override {
        return craftSeconds(registry, doing.player, usableItems(registry, doing.player), recipeOf(doing.task));
    }
    Needs needs(const entt::registry&, const std::vector<entt::entity>&, const Task& task) const override {
        return {recipeOf(task).tools, recipeOf(task).materials, entt::null, recipeOf(task).fasterWith};
    }
    Outcome finish(entt::registry& registry, const Doing& doing) const override {
        const Recipe& recipe = recipeOf(doing.task);
        craft(registry, doing.player, recipe);
        riskAccident(registry, doing.player, recipe.accidents, recipe.skill);
        Outcome outcome{.again = doing.task.repeat != 0};
        if (recipe.skill) outcome.learned.push_back({*recipe.skill, recipe.experience});
        return outcome;
    }

    // Only when he picked a station, or an item that lies somewhere.
    entt::entity tooFarFrom(const entt::registry& registry, const Doing& doing) const override {
        const entt::entity target = doing.task.target;
        const bool isPlace = registry.valid(target) && registry.any_of<Building, Item>(target);
        return isPlace ? ifFar(registry, doing.player, target) : entt::entity(entt::null);
    }
    bool canWaitTwice() const override { return true; }
};

const PlayerAction& craftAction() {
    static const CraftAction action;
    return action;
}
