#include "player_action.h"
#include "shared/building.h"
#include "shared/components.h"
#include "shared/items.h"
#include <engine/scene/components.h>

const PlayerAction& actionOf(const Task& task) {
    switch (task.kind) {
    case Task::Craft: return craftAction();
    case Task::Build: return buildAction();
    case Task::Deliver: return deliverAction();
    case Task::Cancel: return cancelAction();
    case Task::TakeApart: return takeApartAction();
    case Task::Chop: return chopAction();
    case Task::Pick: return pickAction();
    case Task::Sleep: return sleepAction();
    case Task::Light: return lightAction();
    case Task::Fuel: return fuelAction();
    case Task::Open: return openAction();
    case Task::BreakGlass: return breakGlassAction();
    case Task::Treat: return treatAction();
    case Task::TakeOff: return takeOffAction();
    case Task::Sharpen: return sharpenAction();
    case Task::Repair: return repairAction();
    case Task::Wash: return washAction();
    case Task::Read: return readAction();
    case Task::Eat: return eatAction();
    case Task::Move: return moveAction();
    case Task::Place: return placeAction();
    default: return approachAction();
    }
}

entt::entity ifFar(const entt::registry& registry, entt::entity player, entt::entity thing) {
    const bool isFar = stillHas<Transform>(registry, thing) && !isInReach(registry, player, thing);
    return isFar ? thing : entt::entity(entt::null);
}

entt::entity PlayerAction::tooFarFrom(const entt::registry& registry, const Doing& doing) const {
    return ifFar(registry, doing.player, doing.task.target);
}

// Only walks to something, and then his own game opens it.
class ApproachAction : public PlayerAction {
    bool isThere(const entt::registry& registry, const Doing& doing) const override {
        return stillHas<Transform>(registry, doing.task.target) && registry.any_of<Item, Building, Blueprint, Corpse>(doing.task.target);
    }
    std::string problem(const entt::registry& registry, const Doing& doing, const std::vector<entt::entity>&) const override {
        return isInReach(registry, doing.player, doing.task.target) ? "" : "Too far away";
    }
    float seconds(const entt::registry&, const Doing&) const override { return 0; }
    Outcome finish(entt::registry&, const Doing&) const override { return {.worldChanged = false, .opensIt = true}; }
};

const PlayerAction& approachAction() {
    static const ApproachAction action;
    return action;
}
