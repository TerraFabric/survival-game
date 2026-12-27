#include "item_actions.h"
#include "player_action.h"
#include "server/grabbing.h"
#include "shared/items.h"
#include "shared/knowledge.h"
#include "shared/needs.h"
#include "shared/placing.h"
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
