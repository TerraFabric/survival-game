#include "player_action.h"
#include "server/accidents.h"
#include "server/combat.h"
#include "shared/building.h"
#include "shared/combat.h"
#include "shared/items.h"

// What the actions here do to a blueprint or a building.

static const BuildingType& plannedIn(const entt::registry& registry, const Task& task) {
    return typeOf(registry.get<Blueprint>(task.target).id);
}

// Turns a blueprint with all its materials into the real thing.
class FinishBuilding : public PlayerAction {
    bool isHardWork() const override { return true; }
    bool isThere(const entt::registry& registry, const Doing& doing) const override { return stillHas<Blueprint>(registry, doing.task.target); }
    std::string problem(const entt::registry& registry, const Doing& doing, const std::vector<entt::entity>& usable) const override {
        return buildProblem(registry, doing.player, usable, doing.task.target);
    }
    bool isBlocked(const entt::registry& registry, const Doing& doing) const override { return isSomeoneInside(registry, doing.task.target); }
    float seconds(const entt::registry& registry, const Doing& doing) const override {
        const BuildingType& type = plannedIn(registry, doing.task);
        return type.seconds * slownessOf(registry, doing.player, type.tools);
    }
    Needs needs(const entt::registry& registry, const std::vector<entt::entity>&, const Task& task) const override {
        return {plannedIn(registry, task).tools};
    }
    Outcome finish(entt::registry& registry, const Doing& doing) const override {
        const BuildingType& type = plannedIn(registry, doing.task);
        ::finish(registry, doing.task.target);
        riskAccident(registry, doing.player, type.accidents, type.skill);
        Outcome outcome;
        if (type.skill) outcome.learned.push_back({*type.skill, type.experience});
        return outcome;
    }
};

// Brings materials to a blueprint, one kind at a time.
class DeliverMaterials : public PlayerAction {
    bool isThere(const entt::registry& registry, const Doing& doing) const override {
        const Task& task = doing.task;
        if (!stillHas<Blueprint>(registry, task.target)) return false;
        return task.recipe >= Task::allMaterials && task.recipe < int(plannedIn(registry, task).materials.size()); // anyone can send any number
    }
    std::string problem(const entt::registry& registry, const Doing& doing, const std::vector<entt::entity>& usable) const override {
        return deliverProblem(registry, doing.player, usable, doing.task.target, doing.task.recipe);
    }
    float seconds(const entt::registry&, const Doing&) const override { return 0.5f; }
    Needs needs(const entt::registry& registry, const std::vector<entt::entity>& usable, const Task& task) const override {
        std::optional<size_t> next = nextMaterial(registry, usable, task.target, task.recipe);
        if (!next) return {};
        const Work::Part& part = plannedIn(registry, task).materials[*next];
        return {{}, {{part.item, part.count - registry.get<Blueprint>(task.target).delivered[*next]}}};
    }
    Outcome finish(entt::registry& registry, const Doing& doing) const override {
        deliver(registry, doing.player, doing.task.target, doing.task.recipe);
        return {.again = true}; // with the next material
    }
};

// Removes a blueprint.
class CancelBlueprint : public PlayerAction {
    bool isThere(const entt::registry& registry, const Doing& doing) const override { return stillHas<Blueprint>(registry, doing.task.target); }
    std::string problem(const entt::registry& registry, const Doing& doing, const std::vector<entt::entity>&) const override {
        return isInReach(registry, doing.player, doing.task.target) ? "" : "Too far away";
    }
    float seconds(const entt::registry&, const Doing&) const override { return 0; }
    Outcome finish(entt::registry& registry, const Doing& doing) const override {
        cancel(registry, doing.player, doing.task.target);
        return {};
    }
};

class TakeApart : public PlayerAction {
    bool isHardWork() const override { return true; }
    bool isThere(const entt::registry& registry, const Doing& doing) const override { return stillHas<Building>(registry, doing.task.target); }
    std::string problem(const entt::registry& registry, const Doing& doing, const std::vector<entt::entity>& usable) const override {
        return takeApartProblem(registry, doing.player, usable, doing.task.target);
    }
    float seconds(const entt::registry& registry, const Doing& doing) const override {
        const BuildingType& type = typeOf(registry.get<Building>(doing.task.target).id);
        return takeApartSeconds(type) * slownessOf(registry, doing.player, type.tools);
    }
    Needs needs(const entt::registry& registry, const std::vector<entt::entity>&, const Task& task) const override {
        return {typeOf(registry.get<Building>(task.target).id).tools};
    }
    Outcome finish(entt::registry& registry, const Doing& doing) const override {
        const BuildingType& type = typeOf(registry.get<Building>(doing.task.target).id);
        takeApart(registry, doing.player, doing.task.target);
        riskAccident(registry, doing.player, type.accidents, type.skill);
        return {};
    }
};

// Opens or closes a door or a window.
class OpenOrClose : public PlayerAction {
    bool isThere(const entt::registry& registry, const Doing& doing) const override { return stillHas<Building>(registry, doing.task.target) && canOpen(registry, doing.task.target); }
    std::string problem(const entt::registry& registry, const Doing& doing, const std::vector<entt::entity>&) const override {
        return openProblem(registry, doing.player, doing.task.target);
    }
    bool isBlocked(const entt::registry& registry, const Doing& doing) const override { return !doing.task.recipe && isSomeoneInOpening(registry, doing.task.target); }
    float seconds(const entt::registry&, const Doing&) const override { return 0; }
    Outcome finish(entt::registry& registry, const Doing& doing) const override {
        setOpen(registry, doing.task.target, doing.task.recipe != 0);
        return {};
    }
};

// With what he has in his hands, or with his bare hands.
class BreakGlass : public PlayerAction {
    bool isThere(const entt::registry& registry, const Doing& doing) const override {
        return stillHas<Building, Glass>(registry, doing.task.target) && registry.get<Glass>(doing.task.target).isInTheWay();
    }
    std::string problem(const entt::registry& registry, const Doing& doing, const std::vector<entt::entity>&) const override {
        return isInReach(registry, doing.player, doing.task.target) ? "" : "Too far away";
    }
    float seconds(const entt::registry&, const Doing&) const override { return 0.5f; }
    Outcome finish(entt::registry& registry, const Doing& doing) const override {
        breakGlass(registry, doing.player, doing.task.target, weaponInHands(registry, doing.player) == entt::null);
        return {};
    }
};

const PlayerAction& openAction() {
    static const OpenOrClose action;
    return action;
}
const PlayerAction& breakGlassAction() {
    static const BreakGlass action;
    return action;
}
const PlayerAction& buildAction() {
    static const FinishBuilding action;
    return action;
}
const PlayerAction& deliverAction() {
    static const DeliverMaterials action;
    return action;
}
const PlayerAction& cancelAction() {
    static const CancelBlueprint action;
    return action;
}
const PlayerAction& takeApartAction() {
    static const TakeApart action;
    return action;
}
