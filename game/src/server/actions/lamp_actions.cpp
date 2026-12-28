#include "player_action.h"
#include "shared/items.h"
#include "shared/lamps.h"
#include <engine/scene/components.h>

// What both have in common: first he has to get to the lamp. It can stand in the world, or be an item inside of something.
class AboutLamp : public PlayerAction {
protected:
    bool isThere(const entt::registry& registry, const Doing& doing) const override {
        return stillHas<Lamp>(registry, doing.task.target) && lampTypeOf(registry, doing.task.target);
    }
    entt::entity tooFarFrom(const entt::registry& registry, const Doing& doing) const override {
        if (canReach(registry, doing.player, doing.task.target)) return entt::null;
        return ifFar(registry, doing.player, lyingThing(registry, doing.task.target));
    }
};

// Lights it, or puts it out.
class LightAction : public AboutLamp {
    std::string problem(const entt::registry& registry, const Doing& doing, const std::vector<entt::entity>& usable) const override {
        return lightProblem(registry, doing.player, usable, doing.task.target, doing.task.recipe != 0);
    }
    float seconds(const entt::registry&, const Doing& doing) const override { return doing.task.recipe ? 1.2f : 0.5f; }
    // One that stands in the world stays there. Another one has to come out of the bag, because it doesn't burn in there.
    Needs needs(const entt::registry& registry, const std::vector<entt::entity>&, const Task& task) const override {
        if (!task.recipe || registry.all_of<Transform>(task.target)) return {};
        return {{}, {}, task.target};
    }
    Outcome finish(entt::registry& registry, const Doing& doing) const override {
        setLight(registry, doing.player, doing.task.target, doing.task.recipe != 0);
        return {};
    }
    bool isAboutItem() const override { return true; }
};

class FuelAction : public AboutLamp {
    bool isThere(const entt::registry& registry, const Doing& doing) const override {
        if (!AboutLamp::isThere(registry, doing)) return false;
        return doing.task.recipe >= 0 && doing.task.recipe < int(lampTypeOf(registry, doing.task.target)->fuels.size()); // anyone can send any number
    }
    std::string problem(const entt::registry& registry, const Doing& doing, const std::vector<entt::entity>& usable) const override {
        return fuelProblem(registry, doing.player, usable, doing.task.target, doing.task.recipe);
    }
    float seconds(const entt::registry&, const Doing&) const override { return 1; }
    Needs needs(const entt::registry& registry, const std::vector<entt::entity>&, const Task& task) const override {
        return {{}, {{findItem(lampTypeOf(registry, task.target)->fuels[task.recipe].item), 1}}};
    }
    Outcome finish(entt::registry& registry, const Doing& doing) const override {
        addFuel(registry, doing.player, doing.task.target, doing.task.recipe);
        return {};
    }
    bool canWaitTwice() const override { return true; }
};

const PlayerAction& lightAction() {
    static const LightAction action;
    return action;
}
const PlayerAction& fuelAction() {
    static const FuelAction action;
    return action;
}
