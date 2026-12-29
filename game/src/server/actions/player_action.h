#pragma once
#include "shared/commands.h"
#include "shared/skills.h"
#include "shared/work.h"
#include <entt/entt.hpp>
#include <string>
#include <vector>

// Who does it, and what it is about.
struct Doing {
    entt::entity player;
    const Task& task;
    const ItemAction& move; // only for Move and Place
};

// What he has to take before the work begins. See grabbing.h.
struct Needs {
    std::vector<std::string> tools;
    std::vector<Work::Part> materials;
    entt::entity item = entt::null; // this very one
    std::string fasterWith{};       // a use of a tool that he doesn't have to take, but that helps and wears out if he carries it
};

// What the server still has to do when an action is done.
struct Outcome {
    struct Learned {
        SkillId skill;
        float experience;
    };
    std::vector<Learned> learned{};
    bool worldChanged = true;
    bool again = false;     // the same once more, if that is possible
    bool tellHim = false;   // something changed that only he sees: what he knows, or his needs
    bool opensIt = false;   // his own game opens what he walked to
    std::string says{};     // what to tell him, such as that it went wrong
};

// The rules of one kind of Task. Each kind has its own class in this folder, so all about chopping is in one place.
// The server does what is the same for all of them: walking there, grabbing what it needs, waiting, and the list of what comes next.
// These objects are only rules. What a player is doing is in his Task, so everyone can use the same object.
class PlayerAction {
public:
    virtual ~PlayerAction() = default;

    // Is what it is about still there? The server asks this first, before any of the questions below.
    virtual bool isThere(const entt::registry& registry, const Doing& doing) const = 0;
    // Why he can't do it from where he is, or an empty text if he can.
    // Usable: the items to choose from, see usableItems.
    virtual std::string problem(const entt::registry& registry, const Doing& doing, const std::vector<entt::entity>& usable) const = 0;
    virtual float seconds(const entt::registry& registry, const Doing& doing) const = 0; // of the work itself
    virtual Outcome finish(entt::registry& registry, const Doing& doing) const = 0;      // does it

    // Most actions don't have to say anything about these.
    virtual Needs needs(const entt::registry&, const std::vector<entt::entity>& /*usable*/, const Task&) const { return {}; }
    virtual entt::entity tooFarFrom(const entt::registry& registry, const Doing& doing) const; // the thing he has to walk to first, or null
    virtual bool isBlocked(const entt::registry&, const Doing&) const { return false; } // someone is in the way
    virtual bool isHardWork() const { return false; }  // costs breath
    virtual bool isAboutItem() const { return false; } // one that he takes or uses, and not something that stays where it is
    virtual bool canWaitTwice() const { return false; } // or a second click on the same thing changes nothing
};

const PlayerAction& actionOf(const Task& task);

// The same thing, if it lies or stands too far away, and else null.
entt::entity ifFar(const entt::registry& registry, entt::entity player, entt::entity thing);

template <typename... Components>
bool stillHas(const entt::registry& registry, entt::entity entity) {
    return registry.valid(entity) && registry.all_of<Components...>(entity);
}

// One for each kind. A new one also needs a line in actionOf.
const PlayerAction& craftAction();
const PlayerAction& buildAction();
const PlayerAction& deliverAction();
const PlayerAction& cancelAction();
const PlayerAction& takeApartAction();
const PlayerAction& chopAction();
const PlayerAction& pickAction();
const PlayerAction& sleepAction();
const PlayerAction& lightAction();
const PlayerAction& fuelAction();
const PlayerAction& openAction();
const PlayerAction& breakGlassAction();
const PlayerAction& treatAction();
const PlayerAction& takeOffAction();
const PlayerAction& sharpenAction();
const PlayerAction& repairAction();
const PlayerAction& washAction();
const PlayerAction& readAction();
const PlayerAction& eatAction();
const PlayerAction& moveAction();
const PlayerAction& placeAction();
const PlayerAction& approachAction();
