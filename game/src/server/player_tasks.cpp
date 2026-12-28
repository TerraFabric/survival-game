#include "player_tasks.h"
#include "actions/item_actions.h"
#include "actions/player_action.h"
#include "accidents.h"
#include "grabbing.h"
#include "shared/combat.h"
#include "shared/components.h"
#include "shared/crafting.h"
#include "shared/items.h"
#include "shared/knowledge.h"
#include "shared/needs.h"
#include "shared/path.h"
#include "shared/player.h"
#include "shared/tool_care.h"
#include <algorithm>
#include <engine/scene/components.h>
#include <optional>
#include <utility>

void PlayerTasks::add(const ItemAction& action) {
    if (isAlreadyThere(action)) return; // such as when he drags it within one list
    if (action.kind == ItemAction::Read) plan({{Task::Read, 0, action.item}});
    else if (action.kind == ItemAction::Eat) plan({{Task::Eat, 0, action.item}});
    else plan({{action.kind == ItemAction::Place ? Task::Place : Task::Move, 0, action.item}, action});
}

bool PlayerTasks::isAlreadyThere(const ItemAction& action) const {
    if (!registry.valid(action.item)) return false;
    if (action.kind == ItemAction::Drop) return registry.all_of<Transform>(action.item);
    if (action.kind != ItemAction::Put || !registry.valid(action.container)) return false;
    const Container* container = registry.try_get<Container>(action.container);
    return container && std::find(container->items.begin(), container->items.end(), action.item) != container->items.end();
}

// What the problem would be if he stood there, with everything that is there and what he can take along from here.
// So he doesn't grab things or walk for nothing.
std::string PlayerTasks::problemAt(const Task& task, glm::vec3 position) {
    glm::vec3& own = registry.get<Transform>(player).position;
    std::vector<entt::entity> usable = usableItems(registry, player);
    const glm::vec3 before = std::exchange(own, position);
    for (entt::entity item : usableItems(registry, player))
        if (std::find(usable.begin(), usable.end(), item) == usable.end()) usable.push_back(item);
    std::string problem = actionOf(task).problem(registry, {player, task, move}, usable);
    if (problem.empty()) problem = grabProblem(registry, player, usable, task, thingsToGrab(registry, player, usable, task));
    own = before;
    return problem;
}

void PlayerTasks::plan(const Job& job) {
    const size_t most = 50;
    auto isSame = [&](const Task& other) { // a second click changes nothing. Making or moving more than once is fine
        return !actionOf(job.task).canWaitTwice() && other.kind == job.task.kind && other.target == job.task.target && other.recipe == job.task.recipe;
    };
    const Task* now = registry.try_get<Task>(player);
    if (now && isSame(*now)) return;
    if (std::any_of(jobs.begin(), jobs.end(), [&](const Job& other) { return isSame(other.task); })) return;
    if (jobs.size() >= most) say("You have enough to do for now");
    else jobs.push_back(job);
}

void PlayerTasks::stopAll() {
    registry.remove<Task>(player);
    jobs.clear();
}

bool PlayerTasks::isWorkingHard() const {
    const Task* task = registry.try_get<Task>(player);
    return task && !task->walking && task->grabbing == entt::null && actionOf(*task).isHardWork();
}

void PlayerTasks::update() {
    continueTask();
    startNext();
}

static const std::string gone = "It is no longer there";

// If one is not possible any more, he says why and goes on with the one after it.
void PlayerTasks::startNext() {
    while (!jobs.empty() && !registry.any_of<Task, Vault, Attack>(player)) {
        Job job = jobs.front();
        jobs.pop_front();
        move = job.move;
        startTask(job.task);
    }
}

void PlayerTasks::startTask(const Task& wanted) {
    Task task{wanted.kind, wanted.recipe, wanted.target, wanted.repeat};
    const PlayerAction& action = actionOf(task);
    const Doing doing{player, task, move};
    if (!action.isThere(registry, doing)) return say(gone);
    if (task.kind == Task::Place) task.amount = move.count = moveCount(registry, player, move);

    std::string problem;
    if (action.tooFarFrom(registry, doing) == entt::null) { // or nextStep asks what the problem will be over there
        std::vector<entt::entity> usable = usableItems(registry, player);
        problem = action.problem(registry, doing, usable);
        if (problem.empty()) problem = grabProblem(registry, player, usable, task, thingsToGrab(registry, player, usable, task));
        if (problem.empty() && action.isBlocked(registry, doing)) problem = "Someone is in the way";
    }
    if (problem.empty()) nextStep(task);
    else say(problem);
}

// Grabs the next thing, or walks to where it happens, or begins with the work if he has everything and is there.
// Tools and materials that are close to him come first, and then he walks to the tree or the blueprint. But an item
// that is far away he can only grab after walking to it.
void PlayerTasks::nextStep(Task task) {
    const PlayerAction& action = actionOf(task);
    const Doing doing{player, task, move};
    const entt::entity goal = action.tooFarFrom(registry, doing);
    std::optional<std::vector<glm::vec3>> path;
    auto stop = [&](const std::string& problem) {
        registry.remove<Task>(player);
        say(problem);
    };
    if (goal != entt::null) { // before he grabs anything
        path = findPathTo(registry, player, goal);
        if (!path) return stop("There is no way to get there");
        if (!path->empty())
            if (std::string problem = problemAt(task, path->back()); !problem.empty()) return stop(problem);
    }
    std::vector<Grab> grabs;
    if (goal == entt::null || !action.isAboutItem()) grabs = thingsToGrab(registry, player, usableItems(registry, player), task);
    task.time = 0;
    task.walking = 0;
    task.towards = entt::null;
    task.grabbing = grabs.empty() ? entt::entity(entt::null) : grabs[0].item;
    task.count = !grabs.empty() ? grabs[0].count : task.kind == Task::Move ? moveCount(registry, player, move) : 0;
    task.seconds = grabs.empty() ? action.seconds(registry, doing) : handleSeconds(registry, grabs[0]);
    task.seconds /= partLeft(registry, player, Effect::Working); // slower when he is hungry or sad
    if (grabs.empty() && (goal != entt::null || task.kind == Task::Place)) {
        if (goal == entt::null) path = findPath(registry, player, move.position);
        if (!path) return stop("There is no way to get there");
        glm::vec3 place = goal != entt::null ? registry.get<Transform>(goal).position : move.position;
        task.place = place;
        task.towards = goal;
        // His own game does the walking. This is only how long we wait for it: enough for a slow walk with a heavy load through high grass.
        task.walking = !path->empty();
        if (task.walking) task.seconds = (3 + 1.5f * float(path->size())) / partLeft(registry, player, Effect::Walking);
    }
    const entt::entity about = grabs.empty() ? task.target : task.grabbing;
    const Transform* thing = registry.valid(about) ? registry.try_get<Transform>(about) : nullptr;
    const bool places = grabs.empty() && task.kind == Task::Place;
    if (!task.walking && (thing || places)) { // look at it
        Transform& transform = registry.get<Transform>(player);
        glm::vec3 way = (places ? move.position : thing->position) - transform.position;
        if (glm::length(glm::vec2(way.x, way.z)) > 0.1f) transform.angles.y = glm::atan(way.x, way.z);
    }
    registry.emplace_or_replace<Task>(player, task);
}

void PlayerTasks::continueTask() {
    if (!registry.all_of<Task>(player)) return;
    Task task = registry.get<Task>(player);
    auto stop = [&](const std::string& problem) {
        registry.remove<Task>(player);
        say(problem);
    };

    const PlayerAction& action = actionOf(task);
    const Doing doing{player, task, move};
    // Asked again every time, because others can take things or finish it first. Nothing is used up before the end.
    if (!action.isThere(registry, doing)) return stop(gone);
    const std::vector<entt::entity> usable = usableItems(registry, player);
    const entt::entity goal = action.tooFarFrom(registry, doing);
    const bool isFar = goal != entt::null;
    // While he walks to a thing, the rest has to wait until he stands there: some of it can be in reach before the rest is.
    const bool onTheWay = task.walking && task.towards != entt::null;
    if (!isFar && !onTheWay)
        if (std::string problem = action.problem(registry, doing, usable); !problem.empty()) return stop(problem);
    if (task.grabbing != entt::null) {
        const Item* item = registry.valid(task.grabbing) ? registry.try_get<Item>(task.grabbing) : nullptr;
        if (!item || item->count < task.count || !canReach(registry, player, task.grabbing)) return nextStep(task); // someone took it, but there is another
    } else if (isFar && !task.walking) {
        return nextStep(task); // someone moved it
    } else if (!onTheWay && !thingsToGrab(registry, player, usable, task).empty()) {
        return nextStep(task); // he put something away that he needs
    }

    if (task.walking && registry.get<Player>(player).speed == 0) { // he stopped, so he can be there
        if (goal != task.towards) return nextStep(task); // it is in reach now, or somewhere else
        auto path = isFar ? findPathTo(registry, player, goal) : findPath(registry, player, move.position);
        if (!path || path->empty()) return nextStep(task);
    }

    task.time = std::min(task.time + tickSeconds, task.seconds);
    bool ready = task.time >= task.seconds;
    if (ready && task.grabbing == entt::null) ready = !action.isBlocked(registry, doing); // wait until he is gone
    if (!ready) {
        registry.replace<Task>(player, task);
        return;
    }
    if (task.walking) return stop("There is no way to get there");
    if (task.grabbing == entt::null) {
        registry.remove<Task>(player);
        finishTask(task);
        return;
    }
    if (std::string problem = grabProblem(registry, player, usable, task, {{task.grabbing, task.count}}); !problem.empty()) return stop(problem);
    const bool wasCarried = isCarried(registry, player, task.grabbing);
    entt::entity held = grab(registry, player, task, {task.grabbing, task.count});
    news.worldChanged = true;
    if (held == entt::null) return stop("There is no room for it in your hands");
    if (task.kind == Task::Read || task.kind == Task::Eat || task.kind == Task::Treat) task.target = held; // one of a stack is another item than the stack was
    if (task.kind == Task::Place) {
        // He took more than one of it, and what is still waiting is about those too.
        for (Job& job : jobs)
            if (!wasCarried && job.task.kind == Task::Place && job.move.item == task.target) job.move.item = job.task.target = held;
        task.target = move.item = held;
    }
    nextStep(task);
}

// Each tool that he worked with was used once more, and can break.
void PlayerTasks::wearTools(const Task& task) {
    const std::vector<entt::entity> usable = usableItems(registry, player);
    const Needs needs = actionOf(task).needs(registry, usable, task);
    const std::vector<entt::entity>& held = registry.get<Container>(registry.get<Carrier>(player).containers.front()).items;
    std::vector<entt::entity> used;
    auto add = [&](entt::entity tool) { // one tool can have two uses
        if (tool != entt::null && std::find(used.begin(), used.end(), tool) == used.end()) used.push_back(tool);
    };
    for (const std::string& use : needs.tools) add(bestTool(registry, held, use));
    add(fasterTool(registry, player, usable, needs.fasterWith));
    for (entt::entity tool : used) {
        if (!happens(wearRisk(registry, player))) continue; // he was careful
        if (std::string broke = wearOut(registry, player, tool); !broke.empty()) say(broke);
        news.worldChanged = true;
    }
}

void PlayerTasks::finishTask(const Task& task) {
    const PlayerAction& action = actionOf(task);
    const Doing doing{player, task, move};
    wearTools(task); // before the end of the work, which can remove what it is about, or give him a new tool
    const Outcome outcome = action.finish(registry, doing);
    for (const Outcome::Learned& learned : outcome.learned) {
        if (learned.experience <= 0) continue;
        news.newSkills = true;
        news.worldChanged |= gainExperience(registry, player, learned.skill, learned.experience); // his limits can be higher now
    }
    news.newSkills |= outcome.tellHim;
    news.worldChanged |= outcome.worldChanged;
    if (!outcome.says.empty()) say(outcome.says);
    if (outcome.opensIt) news.arrivedAt.push_back(task.target);
    if (outcome.again && action.isThere(registry, doing) && action.problem(registry, doing, usableItems(registry, player)).empty())
        startTask(task);
}

void PlayerTasks::say(const std::string& text) { news.texts.push_back(text); }

PlayerTasks::News PlayerTasks::takeNews() { return std::exchange(news, {}); }
