#include "item_actions.h"
#include "player_action.h"
#include "server/accidents.h"
#include "server/grabbing.h"
#include "shared/building.h"
#include "shared/clothes.h"
#include "shared/health.h"
#include "shared/items.h"
#include "shared/knowledge.h"
#include "shared/needs.h"
#include "shared/placing.h"
#include "shared/tool_care.h"
#include <algorithm>
#include <engine/scene/components.h>

int moveCount(const entt::registry& registry, entt::entity player, const ItemAction& action) {
    int all = registry.get<Item>(action.item).count;
    if (action.count > 0 && (action.kind == ItemAction::Put || action.kind == ItemAction::Place)) all = std::min(action.count, all);
    if (action.kind == ItemAction::Split) return std::min(action.count, all - 1); // someone can have taken some
    if (action.kind == ItemAction::Put) return std::min(all, roomInside(registry, player, action.item, action.container).count);
    return all;
}

// What the actions here have in common: first he has to get to the item.
class AboutItem : public PlayerAction {
protected:
    bool isThere(const entt::registry& registry, const Doing& doing) const override { return stillHas<Item>(registry, doing.task.target); }
    bool isAboutItem() const override { return true; }
    entt::entity tooFarFrom(const entt::registry& registry, const Doing& doing) const override {
        if (canReach(registry, doing.player, doing.task.target)) return entt::null;
        return ifFar(registry, doing.player, lyingThing(registry, doing.task.target));
    }
};

class ReadAction : public AboutItem {
    std::string problem(const entt::registry& registry, const Doing& doing, const std::vector<entt::entity>&) const override {
        if (!canReach(registry, doing.player, doing.task.target)) return "Too far away";
        return teachesSomethingNew(registry, doing.player, registry.get<Item>(doing.task.target).id) ? "" : "There is nothing new for you in it";
    }
    float seconds(const entt::registry& registry, const Doing& doing) const override { return readingSeconds(registry.get<Item>(doing.task.target).id); }
    Needs needs(const entt::registry&, const std::vector<entt::entity>&, const Task& task) const override { return {{}, {}, task.target}; }
    Outcome finish(entt::registry& registry, const Doing& doing) const override {
        learnFromReading(registry, doing.player, registry.get<Item>(doing.task.target).id);
        return {.worldChanged = false, .tellHim = true};
    }
};

// Also for drinking.
class EatAction : public AboutItem {
    bool isThere(const entt::registry& registry, const Doing& doing) const override {
        return AboutItem::isThere(registry, doing) && registry.get<Item>(doing.task.target).type().meal;
    }
    std::string problem(const entt::registry& registry, const Doing& doing, const std::vector<entt::entity>&) const override {
        return canReach(registry, doing.player, doing.task.target) ? "" : "Too far away";
    }
    float seconds(const entt::registry& registry, const Doing& doing) const override { return registry.get<Item>(doing.task.target).type().meal->seconds; }
    Needs needs(const entt::registry&, const std::vector<entt::entity>&, const Task& task) const override { return {{}, {}, task.target}; }
    Outcome finish(entt::registry& registry, const Doing& doing) const override {
        consume(registry, doing.player, doing.task.target);
        return {.tellHim = true};
    }
    bool canWaitTwice() const override { return true; }
};

static bool isPart(int number) { return number >= 0 && number < partCount(); } // anyone can send any number

// Uses something on one of his wounds, such as a bandage.
class TreatAction : public AboutItem {
    static const Treatment& treatmentOf(const entt::registry& registry, const Doing& doing) { return *registry.get<Item>(doing.task.target).type().treatment; }

    bool isThere(const entt::registry& registry, const Doing& doing) const override {
        return isPart(doing.task.recipe) && AboutItem::isThere(registry, doing) && registry.get<Item>(doing.task.target).type().treatment;
    }
    std::string problem(const entt::registry& registry, const Doing& doing, const std::vector<entt::entity>&) const override {
        if (!canReach(registry, doing.player, doing.task.target)) return "Too far away";
        return treatProblem(registry, doing.player, treatmentOf(registry, doing), PartId(doing.task.recipe));
    }
    float seconds(const entt::registry& registry, const Doing& doing) const override { return treatSeconds(registry, doing.player, treatmentOf(registry, doing)); }
    Needs needs(const entt::registry&, const std::vector<entt::entity>&, const Task& task) const override { return {{}, {}, task.target}; }
    Outcome finish(entt::registry& registry, const Doing& doing) const override {
        const Treatment& treatment = treatmentOf(registry, doing);
        treat(registry, doing.player, doing.task.target, PartId(doing.task.recipe));
        return {.learned = {{treatment.skill, treatment.experience}}, .tellHim = true};
    }
};

// Makes a blade sharp again. The task has the way: with something such as a whetstone, or at a grindstone.
class SharpenAction : public AboutItem {
    static SharpeningWay wayOf(const Task& task) { return sharpeningWays()[task.recipe]; }

    bool isThere(const entt::registry& registry, const Doing& doing) const override {
        const int way = doing.task.recipe; // anyone can send any number
        if (way < 0 || way >= int(sharpeningWays().size())) return false;
        return AboutItem::isThere(registry, doing) && registry.all_of<Durability>(doing.task.target) && registry.get<Item>(doing.task.target).type().sharpness > 0;
    }
    std::string problem(const entt::registry& registry, const Doing& doing, const std::vector<entt::entity>& usable) const override {
        return sharpenProblem(registry, doing.player, usable, doing.task.target, wayOf(doing.task));
    }
    // He walks to the grindstone, but only with a blade that he carries. Else he would go back for the blade, and never be done.
    entt::entity tooFarFrom(const entt::registry& registry, const Doing& doing) const override {
        const SharpeningWay way = wayOf(doing.task);
        if (!way.building || !isCarried(registry, doing.player, doing.task.target)) return AboutItem::tooFarFrom(registry, doing);
        const entt::entity place = closestOf(registry, doing.player, *way.building);
        return place == entt::null ? place : ifFar(registry, doing.player, place);
    }
    float seconds(const entt::registry&, const Doing& doing) const override { return wayOf(doing.task).how.seconds; }
    Needs needs(const entt::registry&, const std::vector<entt::entity>&, const Task& task) const override {
        Needs needs{.item = task.target};
        if (const SharpeningWay way = wayOf(task); way.item) needs.materials.push_back({*way.item, 1}); // it isn't used up, but he has to hold it
        return needs;
    }
    Outcome finish(entt::registry& registry, const Doing& doing) const override {
        const SharpeningWay way = wayOf(doing.task);
        Outcome outcome;
        float experience = 2;
        if (happens(slipRisk(registry, doing.player, way.how))) {
            slip(registry, doing.task.target);
            outcome.says = "You slipped, and damaged the blade";
        } else {
            experience += 18 * sharpen(registry, doing.task.target); // little for a blade that was almost sharp
        }
        outcome.learned.push_back({maintenanceSkill(), experience});
        for (entt::entity item : usableItems(registry, doing.player)) // a whetstone wears out too
            if (way.item && registry.get<Item>(item).id == *way.item) {
                if (std::string broke = wearOut(registry, doing.player, item); !broke.empty()) outcome.says += (outcome.says.empty() ? "" : ". ") + broke;
                break;
            }
        return outcome;
    }
};

// Gives a worn tool some of its condition back. The task has the way: a place in the "repair" of its type.
class RepairAction : public AboutItem {
    bool isThere(const entt::registry& registry, const Doing& doing) const override {
        if (!AboutItem::isThere(registry, doing) || !registry.all_of<Durability>(doing.task.target)) return false;
        return doing.task.recipe >= 0 && doing.task.recipe < int(registry.get<Item>(doing.task.target).type().repair.size());
    }
    std::string problem(const entt::registry& registry, const Doing& doing, const std::vector<entt::entity>& usable) const override {
        return repairProblem(registry, doing.player, usable, doing.task.target, doing.task.recipe);
    }
    float seconds(const entt::registry&, const Doing&) const override { return 8; }
    Needs needs(const entt::registry& registry, const std::vector<entt::entity>&, const Task& task) const override {
        return {{}, {repairMaterial(registry.get<Item>(task.target).type(), task.recipe)}, task.target};
    }
    Outcome finish(entt::registry& registry, const Doing& doing) const override {
        const entt::entity tool = doing.task.target;
        const int way = doing.task.recipe;
        const bool works = !happens(repairRisk(registry, doing.player, tool, way));
        const Mending& mends = *typeOf(repairMaterial(registry.get<Item>(tool).type(), way).item).mends;
        repair(registry, doing.player, tool, way, works);
        return {.learned = {{maintenanceSkill(), works ? mends.experience : mends.experience / 4}}, .says = works ? "" : "The repair failed"};
    }
};

// Makes a piece of clothing clean again, at a well. He can keep it on.
class WashAction : public AboutItem {
    bool isThere(const entt::registry& registry, const Doing& doing) const override {
        return AboutItem::isThere(registry, doing) && registry.all_of<Clothing>(doing.task.target);
    }
    std::string problem(const entt::registry& registry, const Doing& doing, const std::vector<entt::entity>&) const override {
        return washProblem(registry, doing.player, doing.task.target);
    }
    // He walks to the water, but only with something that he carries. Else he would go back for it, and never be done.
    entt::entity tooFarFrom(const entt::registry& registry, const Doing& doing) const override {
        if (!isCarried(registry, doing.player, doing.task.target)) return AboutItem::tooFarFrom(registry, doing);
        return ifFar(registry, doing.player, washingPlace(registry, doing.player));
    }
    float seconds(const entt::registry& registry, const Doing& doing) const override {
        const entt::entity place = washingPlace(registry, doing.player);
        return place == entt::null ? 0 : typeOf(registry.get<Building>(place).id).washes;
    }
    Outcome finish(entt::registry& registry, const Doing& doing) const override {
        wash(registry, doing.task.target);
        return {};
    }
};

class TakeOffAction : public PlayerAction {
    bool isThere(const entt::registry&, const Doing& doing) const override { return isPart(doing.task.recipe); }
    std::string problem(const entt::registry& registry, const Doing& doing, const std::vector<entt::entity>&) const override {
        return registry.get<Health>(doing.player).covers[doing.task.recipe].item >= 0 ? "" : "There is no bandage";
    }
    entt::entity tooFarFrom(const entt::registry&, const Doing&) const override { return entt::null; } // it is on him
    float seconds(const entt::registry&, const Doing&) const override { return 1.5f; }
    Outcome finish(entt::registry& registry, const Doing& doing) const override {
        takeOffBandage(registry, doing.player, PartId(doing.task.recipe));
        return {.tellHim = true};
    }
};

// Everything that an ItemAction can ask, except reading, eating and placing: put it somewhere, wear, drop, split or join it.
class MoveAction : public AboutItem {
    bool isThere(const entt::registry& registry, const Doing& doing) const override {
        return AboutItem::isThere(registry, doing) && (doing.move.kind != ItemAction::Put || stillHas<Container>(registry, doing.move.container));
    }
    std::string problem(const entt::registry& registry, const Doing& doing, const std::vector<entt::entity>&) const override {
        const ItemAction& move = doing.move;
        if (!canReach(registry, doing.player, move.item)) return "Too far away";
        if (move.kind == ItemAction::Wear) {
            Room room = roomToWear(registry, doing.player, move.item);
            return room.count > 0 ? "" : room.problem;
        }
        if (move.kind == ItemAction::Split) return registry.get<Item>(move.item).count > 1 && move.count > 0 ? "" : "There is nothing to split";
        if (move.kind == ItemAction::Join) return sameBeside(registry, move.item).empty() ? "There is no other stack of it here" : "";
        if (move.kind == ItemAction::Put) {
            if (!canOpen(registry, doing.player, move.container)) return "Too far away";
            Room room = roomInside(registry, doing.player, move.item, move.container);
            return room.count > 0 ? "" : room.problem;
        }
        return "";
    }
    float seconds(const entt::registry& registry, const Doing& doing) const override {
        return handleSeconds(registry, {doing.task.target, moveCount(registry, doing.player, doing.move)});
    }
    Outcome finish(entt::registry& registry, const Doing& doing) const override {
        const ItemAction& move = doing.move;
        if (move.kind == ItemAction::Put) put(registry, doing.player, move);
        else if (move.kind == ItemAction::Wear) wear(registry, doing.player, move.item);
        else if (move.kind == ItemAction::Split) splitStack(registry, doing.player, move.item, moveCount(registry, doing.player, move));
        else if (move.kind == ItemAction::Join) joinStacks(registry, move.item);
        else if (!registry.all_of<Transform>(move.item)) drop(registry, doing.player, move.item); // not on the ground yet
        return {};
    }
    static void put(entt::registry& registry, entt::entity player, const ItemAction& move) {
        entt::entity item = move.item;
        const int count = moveCount(registry, player, move);
        if (move.count > 0 && count > 0 && count < registry.get<Item>(item).count) { // the rest of the stack stays where it is
            const ItemId id = registry.get<Item>(item).id;
            removeSome(registry, item, count);
            item = addItem(registry, id, count);
        }
        putInside(registry, player, item, move.container);
    }

    // If he has it, then where it goes can be too far away.
    entt::entity tooFarFrom(const entt::registry& registry, const Doing& doing) const override {
        const entt::entity item = doing.task.target;
        if (!canReach(registry, doing.player, item)) return AboutItem::tooFarFrom(registry, doing);
        const bool putsIt = doing.move.kind == ItemAction::Put && isCarried(registry, doing.player, item);
        return putsIt ? ifFar(registry, doing.player, doing.move.container) : entt::entity(entt::null);
    }
    bool canWaitTwice() const override { return true; }
};

// Puts it down at a place that he chose.
class PlaceAction : public AboutItem {
    // The client only knows about where. The height is ours.
    static glm::vec3 placeOf(const entt::registry& registry, const Doing& doing) {
        glm::vec3 position = doing.move.position;
        position.y = surfaceUnder(registry, position);
        return position;
    }

    std::string problem(const entt::registry& registry, const Doing& doing, const std::vector<entt::entity>&) const override {
        if (!canReach(registry, doing.player, doing.move.item)) return "Too far away";
        return placeItemProblem(registry, placeOf(registry, doing));
    }
    float seconds(const entt::registry& registry, const Doing& doing) const override {
        return handleSeconds(registry, {doing.task.target, moveCount(registry, doing.player, doing.move)});
    }
    Needs needs(const entt::registry&, const std::vector<entt::entity>&, const Task& task) const override { return {{}, {}, task.target}; }
    Outcome finish(entt::registry& registry, const Doing& doing) const override {
        placeItem(registry, doing.move.item, doing.move.count, placeOf(registry, doing), doing.move.angle);
        return {};
    }
    bool canWaitTwice() const override { return true; }
};

const PlayerAction& treatAction() {
    static const TreatAction action;
    return action;
}
const PlayerAction& sharpenAction() {
    static const SharpenAction action;
    return action;
}
const PlayerAction& repairAction() {
    static const RepairAction action;
    return action;
}
const PlayerAction& washAction() {
    static const WashAction action;
    return action;
}
const PlayerAction& takeOffAction() {
    static const TakeOffAction action;
    return action;
}
const PlayerAction& readAction() {
    static const ReadAction action;
    return action;
}
const PlayerAction& eatAction() {
    static const EatAction action;
    return action;
}
const PlayerAction& moveAction() {
    static const MoveAction action;
    return action;
}
const PlayerAction& placeAction() {
    static const PlaceAction action;
    return action;
}
