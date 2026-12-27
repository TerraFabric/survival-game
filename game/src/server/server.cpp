#include "server.h"
#include "grabbing.h"
#include "map.h"
#include "shared/building.h"
#include "shared/components.h"
#include "shared/path.h"
#include "shared/placing.h"
#include "shared/crafting.h"
#include "shared/items.h"
#include "shared/knowledge.h"
#include "shared/player.h"
#include "shared/trees.h"
#include "shared/world_message.h"
#include <algorithm>
#include <cmath>
#include <engine/physics/collider.h>
#include <engine/scene/components.h>
#include <glm/gtc/constants.hpp>

// On a tree that is falling, to know when it lies on the ground.
struct Falling {
    float time = 0; // seconds
};

Server::Server() { buildMap(registry); }

// --- Coming and going

// Only letters that everyone can draw, and not too many. Without any, he gets a number.
static std::string cleanName(const std::string& wanted, int number) {
    const size_t longest = 16;
    std::string name;
    for (char letter : wanted)
        if (letter >= ' ' && letter <= '~' && name.size() < longest && !(name.empty() && letter == ' ')) name += letter;
    return name.empty() ? "Player " + std::to_string(number) : name;
}

std::optional<Goodbye> Server::join(int client, const std::string& id, const std::string& name) {
    if (clientOf(id)) return AlreadyPlaying;
    if (int(clients.size()) >= maxPlayers) return GameFull;
    if (!people.contains(id)) {
        int number = int(people.size()) + 1;
        people[id] = newPlayer(number);
    }
    const SavedPlayer& saved = people[id];
    clients[client] = {.player = restorePlayer(registry, saved, cleanName(name, saved.number)), .id = id};
    changed = true;
    return {};
}

// He leaves the world with everything he carries, and gets it back when he joins again.
void Server::leave(int client) {
    auto found = clients.find(client);
    if (found == clients.end()) return; // he was never let in
    people[found->second.id] = savePlayer(registry, found->second.player);
    removePlayer(registry, found->second.player);
    clients.erase(found);
    changed = true;
}

std::optional<int> Server::clientOf(const std::string& id) const {
    for (const auto& [number, client] : clients)
        if (client.id == id) return number;
    return {};
}

float Server::silence(int client) const { return clients.at(client).silence; }

// --- What the clients send

// Anyone can send anything, so nothing is used before it is checked. A message never says who it is from:
// we know that from the connection, so nobody can send one for another player.
bool Server::receive(int number, Message message) {
    auto found = clients.find(number);
    if (found == clients.end()) return true; // he was just sent away
    Client& client = found->second;
    client.silence = 0;
    if (++client.messages > 1000) return false; // a normal game sends a few, or some hundreds after we were busy

    MessageKind kind = message.get<MessageKind>();
    if (kind == MessageKind::Commands) return receiveCommands(client, message);
    if (kind == MessageKind::Task) {
        Task task = message.get<Task>();
        if (!message.isAllRead() || task.kind < Task::None || task.kind > Task::Cancel) return false;
        if (task.kind == Task::Craft && (task.recipe < 0 || task.recipe >= int(allRecipes().size()))) return false;
        if (task.kind == Task::None) stopAll(client);
        else plan(client, {task});
        return true;
    }
    if (kind == MessageKind::Build) {
        BuildAction action = message.get<BuildAction>();
        if (!message.isAllRead()) return false;
        if (action.building < 0 || action.building >= buildingTypeCount() || action.turns < 0 || action.turns > 3) return false;
        if (!std::isfinite(action.position.x) || !std::isfinite(action.position.y)) return false;
        build(client.player, action);
        return true;
    }
    if (kind != MessageKind::Item) return false;
    ItemAction action = message.get<ItemAction>();
    if (!message.isAllRead() || action.kind < ItemAction::Put || action.kind > ItemAction::Read) return false;
    bool finite = std::isfinite(action.angle);
    for (int axis = 0; axis < 3; ++axis) finite &= std::isfinite(action.position[axis]);
    if (!finite || action.count < 0) return false;
    if (isAlreadyThere(action)) return true; // such as when he drags it within one list
    if (action.kind == ItemAction::Read) plan(client, {{Task::Read, 0, action.item}});
    else plan(client, {{action.kind == ItemAction::Place ? Task::Place : Task::Move, 0, action.item}, action});
    return true;
}

bool Server::receiveCommands(Client& client, Message& message) {
    // Each message repeats the commands that we have not answered yet, in case the one before it got lost.
    unsigned number = message.get<unsigned>();
    int count = message.get<unsigned char>();
    if (count > mostUnanswered) return false;
    for (int i = 0; i < count; ++i, ++number) {
        Command command = message.getCommand();
        if (message.broken()) return false;
        if (number <= client.lastReceived) continue;
        for (int axis = 0; axis < 2; ++axis) command.walk[axis] = std::isfinite(command.walk[axis]) ? std::clamp(command.walk[axis], -2.0f, 2.0f) : 0;
        if (glm::length(command.walk) < 0.5f) command.walk = {0, 0}; // the keys give 1, or a bit more for two of them
        if (!std::isfinite(command.angle)) command.angle = 0;
        command.seconds = std::isfinite(command.seconds) ? std::clamp(command.seconds, 0.0f, 0.1f) : 0;
        client.waiting.push_back({number, command});
        client.lastReceived = number;
    }

    // Too far behind, such as after this computer was busy: skip the oldest. His own game will notice and correct him.
    float seconds = 0;
    for (const Numbered& waiting : client.waiting) seconds += waiting.command.seconds;
    while (seconds > 0.5f || client.waiting.size() > 100) {
        seconds -= client.waiting.front().command.seconds;
        client.lastDone = client.waiting.front().number;
        client.waiting.pop_front();
    }
    return message.isAllRead();
}

bool Server::isAlreadyThere(const ItemAction& action) const {
    if (!registry.valid(action.item)) return false;
    if (action.kind == ItemAction::Drop) return registry.all_of<Transform>(action.item);
    if (action.kind != ItemAction::Put || !registry.valid(action.container)) return false;
    const Container* container = registry.try_get<Container>(action.container);
    return container && std::find(container->items.begin(), container->items.end(), action.item) != container->items.end();
}

// Why he can't move it, or an empty text if he can.
std::string Server::moveProblem(entt::entity player, const ItemAction& action) const {
    if (!registry.valid(action.item) || !registry.all_of<Item>(action.item)) return "It is no longer there";
    if (!canReach(registry, player, action.item)) return "Too far away";
    if (action.kind == ItemAction::Wear) {
        Room room = roomToWear(registry, player, action.item);
        return room.count > 0 ? "" : room.problem;
    }
    if (action.kind == ItemAction::Split) return registry.get<Item>(action.item).count > 1 && action.count > 0 ? "" : "There is nothing to split";
    if (action.kind == ItemAction::Join) return sameBeside(registry, action.item).empty() ? "There is no other stack of it here" : "";
    if (action.kind == ItemAction::Place) {
        glm::vec3 position = action.position;
        position.y = surfaceUnder(registry, position);
        return placeItemProblem(registry, position);
    }
    if (action.kind == ItemAction::Put) {
        if (!registry.valid(action.container) || !registry.all_of<Container>(action.container)) return "It is no longer there";
        if (!canOpen(registry, player, action.container)) return "Too far away";
        Room room = roomInside(registry, player, action.item, action.container);
        return room.count > 0 ? "" : room.problem;
    }
    return "";
}

int Server::moveCount(entt::entity player, const ItemAction& action) const {
    int all = registry.get<Item>(action.item).count;
    if (action.count > 0 && (action.kind == ItemAction::Put || action.kind == ItemAction::Place)) all = std::min(action.count, all);
    if (action.kind == ItemAction::Split) return std::min(action.count, all - 1); // someone can have taken some
    if (action.kind == ItemAction::Put) return std::min(all, roomInside(registry, player, action.item, action.container).count);
    return all;
}

// Ask moveProblem first.
void Server::moveItem(entt::entity player, const ItemAction& action) {
    if (action.kind == ItemAction::Put) {
        entt::entity item = action.item;
        const int count = moveCount(player, action);
        if (action.count > 0 && count > 0 && count < registry.get<Item>(item).count) { // the rest of the stack stays where it is
            const ItemId id = registry.get<Item>(item).id;
            removeSome(registry, item, count);
            item = addItem(registry, id, count);
        }
        putInside(registry, player, item, action.container);
    } else if (action.kind == ItemAction::Wear) {
        wear(registry, player, action.item);
    } else if (action.kind == ItemAction::Split) {
        splitStack(registry, player, action.item, moveCount(player, action));
    } else if (action.kind == ItemAction::Join) {
        joinStacks(registry, action.item);
    } else if (action.kind == ItemAction::Place) {
        glm::vec3 position = action.position;
        position.y = surfaceUnder(registry, position);
        placeItem(registry, action.item, action.count, position, action.angle);
    } else if (!registry.all_of<Transform>(action.item)) { // not on the ground yet
        drop(registry, player, action.item);
    }
    changed = true;
}

void Server::build(entt::entity player, const BuildAction& action) {
    Transform place = placeOnGrid(action.position, action.turns);
    BuildingId id = BuildingId(action.building);
    if (!knows(registry, player, typeOf(id)) || !placeProblem(registry, id, place).empty()) return;
    addBlueprint(registry, id, place, registry.get<Player>(player).number);
    changed = true;
}

// --- Things that take time

// Is this about an item that he has to take or use, or about something that stays where it is?
static bool isAboutItem(const Task& task) { return task.kind == Task::Read || task.kind == Task::Move || task.kind == Task::Place; }

// The part of the next function that is true from everywhere: is what it is about still there?
std::string Server::goneProblem(const Client& client, const Task& task) const {
    if (task.kind == Task::Craft) return "";
    const entt::entity target = task.target, container = client.move.container;
    bool there = registry.valid(target);
    if (there && isAboutItem(task)) there = registry.all_of<Item>(target);
    if (there && task.kind == Task::Move && client.move.kind == ItemAction::Put) there = registry.valid(container) && registry.all_of<Container>(container);
    if (there && task.kind == Task::Chop) there = registry.all_of<Tree>(target);
    if (there && task.kind == Task::TakeApart) there = registry.all_of<Building>(target);
    if (there && (task.kind == Task::Build || task.kind == Task::Deliver || task.kind == Task::Cancel)) there = registry.all_of<Blueprint>(target);
    if (there && task.kind == Task::Approach) there = registry.all_of<Transform>(target) && registry.any_of<Item, Building, Blueprint>(target);
    if (there && task.kind == Task::Deliver) // anyone can send any number
        there = task.recipe >= Task::allMaterials && task.recipe < int(typeOf(registry.get<Blueprint>(target).id).materials.size());
    return there ? "" : "It is no longer there";
}

// The thing he has to walk to first, or null. Ask goneProblem before.
entt::entity Server::tooFarFrom(const Client& client, const Task& task) const {
    const entt::entity player = client.player;
    auto ifFar = [&](entt::entity thing) {
        bool isFar = registry.valid(thing) && registry.all_of<Transform>(thing) && !isInReach(registry, player, thing);
        return isFar ? thing : entt::entity(entt::null);
    };
    if (task.kind == Task::Craft) { // only when he picked a station, or an item that lies somewhere
        bool isPlace = registry.valid(task.target) && registry.any_of<Building, Item>(task.target);
        return isPlace ? ifFar(task.target) : entt::entity(entt::null);
    }
    if (!isAboutItem(task)) return ifFar(task.target);
    if (!canReach(registry, player, task.target)) return ifFar(lyingThing(registry, task.target));
    // He has it. Then where it goes can be too far away.
    bool putsIt = task.kind == Task::Move && client.move.kind == ItemAction::Put && isCarried(registry, player, task.target);
    return putsIt ? ifFar(client.move.container) : entt::entity(entt::null);
}

// What the problem would be if he stood there, with everything that is there and what he can take along from here.
// So he doesn't grab things or walk for nothing.
std::string Server::problemAt(const Client& client, const Task& task, glm::vec3 position) {
    glm::vec3& own = registry.get<Transform>(client.player).position;
    std::vector<entt::entity> usable = usableItems(registry, client.player);
    const glm::vec3 before = std::exchange(own, position);
    for (entt::entity item : usableItems(registry, client.player))
        if (std::find(usable.begin(), usable.end(), item) == usable.end()) usable.push_back(item);
    std::string problem = taskProblem(client, usable, task);
    if (problem.empty()) problem = grabProblem(registry, client.player, usable, task, thingsToGrab(registry, client.player, usable, task));
    own = before;
    return problem;
}

// Why he can't do it from where he is, or an empty text if he can.
std::string Server::taskProblem(const Client& client, const std::vector<entt::entity>& usable, const Task& task) const {
    const entt::entity player = client.player;
    if (task.kind == Task::Move || task.kind == Task::Place) return moveProblem(player, client.move);
    if (task.kind == Task::Craft) return craftProblem(registry, player, usable, allRecipes()[task.recipe]);
    if (std::string gone = goneProblem(client, task); !gone.empty()) return gone;
    if (task.kind == Task::Read) {
        if (!canReach(registry, player, task.target)) return "Too far away";
        return teachesSomethingNew(registry, player, registry.get<Item>(task.target).id) ? "" : "There is nothing new for you in it";
    }
    if (task.kind == Task::Approach || task.kind == Task::Cancel) return isInReach(registry, player, task.target) ? "" : "Too far away";
    if (task.kind == Task::Chop) return chopProblem(registry, player, usable, task.target);
    if (task.kind == Task::TakeApart) return takeApartProblem(registry, player, usable, task.target);
    return task.kind == Task::Build ? buildProblem(registry, player, usable, task.target) : deliverProblem(registry, player, usable, task.target, task.recipe);
}

float Server::workSeconds(const Client& client, const Task& task) const {
    if (task.kind == Task::Move || task.kind == Task::Place) return handleSeconds(registry, {task.target, moveCount(client.player, client.move)});
    if (task.kind == Task::Craft) return allRecipes()[task.recipe].seconds;
    if (task.kind == Task::Read) return readingSeconds(registry.get<Item>(task.target).id);
    if (task.kind == Task::Chop) return chopSeconds(registry, client.player, typeOf(registry.get<Tree>(task.target).id));
    if (task.kind == Task::Build) return typeOf(registry.get<Blueprint>(task.target).id).seconds;
    if (task.kind == Task::TakeApart) return takeApartSeconds(typeOf(registry.get<Building>(task.target).id));
    if (task.kind == Task::Approach || task.kind == Task::Cancel) return 0;
    return 0.5f; // Deliver, for each material
}

void Server::plan(Client& client, const Job& job) {
    const size_t most = 50;
    auto isSame = [&](const Task& other) { // a second click changes nothing. Making or moving more than once is fine
        return job.task.kind != Task::Craft && job.task.kind != Task::Move && job.task.kind != Task::Place && other.kind == job.task.kind && other.target == job.task.target && other.recipe == job.task.recipe;
    };
    const Task* now = registry.try_get<Task>(client.player);
    if (now && isSame(*now)) return;
    if (std::any_of(client.jobs.begin(), client.jobs.end(), [&](const Job& other) { return isSame(other.task); })) return;
    if (client.jobs.size() >= most) say(client, "You have enough to do for now");
    else client.jobs.push_back(job);
}

void Server::stopAll(Client& client) {
    registry.remove<Task>(client.player);
    client.jobs.clear();
}

// If one is not possible any more, he says why and goes on with the one after it.
void Server::startNext(Client& client) {
    while (!client.jobs.empty() && !registry.any_of<Task, Vault>(client.player)) {
        Job job = client.jobs.front();
        client.jobs.pop_front();
        client.move = job.move;
        startTask(client, job.task);
    }
}

void Server::startTask(Client& client, const Task& wanted) {
    Task task{wanted.kind, wanted.recipe, wanted.target, wanted.repeat};
    std::string problem = goneProblem(client, task);
    if (!problem.empty()) return say(client, problem);
    if (task.kind == Task::Place) task.amount = client.move.count = moveCount(client.player, client.move);

    if (tooFarFrom(client, task) == entt::null) { // or nextStep asks what the problem will be over there
        std::vector<entt::entity> usable = usableItems(registry, client.player);
        problem = taskProblem(client, usable, task);
        if (problem.empty()) problem = grabProblem(registry, client.player, usable, task, thingsToGrab(registry, client.player, usable, task));
        if (problem.empty() && task.kind == Task::Build && isSomeoneInside(registry, task.target)) problem = "Someone is in the way";
    }
    if (problem.empty()) nextStep(client, task);
    else say(client, problem);
}

// Grabs the next thing, or walks to where it happens, or begins with the work if he has everything and is there.
// Tools and materials that are close to him come first, and then he walks to the tree or the blueprint. But an item
// that is far away he can only grab after walking to it.
void Server::nextStep(Client& client, Task task) {
    const entt::entity player = client.player;
    const entt::entity goal = tooFarFrom(client, task);
    std::optional<std::vector<glm::vec3>> path;
    auto stop = [&](const std::string& problem) {
        registry.remove<Task>(player);
        say(client, problem);
    };
    if (goal != entt::null) { // before he grabs anything
        path = findPathTo(registry, player, goal);
        if (!path) return stop("There is no way to get there");
        if (!path->empty())
            if (std::string problem = problemAt(client, task, path->back()); !problem.empty()) return stop(problem);
    }
    std::vector<Grab> grabs;
    if (goal == entt::null || !isAboutItem(task)) grabs = thingsToGrab(registry, player, usableItems(registry, player), task);
    task.time = 0;
    task.walking = 0;
    task.towards = entt::null;
    task.grabbing = grabs.empty() ? entt::entity(entt::null) : grabs[0].item;
    task.count = !grabs.empty() ? grabs[0].count : task.kind == Task::Move ? moveCount(player, client.move) : 0;
    task.seconds = grabs.empty() ? workSeconds(client, task) : handleSeconds(registry, grabs[0]);
    if (grabs.empty() && (goal != entt::null || task.kind == Task::Place)) {
        if (goal == entt::null) path = findPath(registry, player, client.move.position);
        if (!path) return stop("There is no way to get there");
        glm::vec3 place = goal != entt::null ? registry.get<Transform>(goal).position : client.move.position;
        task.place = {place.x, place.z};
        task.towards = goal;
        // His own game does the walking. This is only how long we wait for it: enough for a slow walk with a heavy load through high grass.
        task.walking = !path->empty();
        if (task.walking) task.seconds = 3 + 1.5f * float(path->size());
    }
    const Transform* thing = registry.valid(task.target) ? registry.try_get<Transform>(task.target) : nullptr;
    if (grabs.empty() && !task.walking && (thing || task.kind == Task::Place)) { // look at it
        Transform& transform = registry.get<Transform>(player);
        glm::vec3 way = (task.kind == Task::Place ? client.move.position : thing->position) - transform.position;
        if (glm::length(glm::vec2(way.x, way.z)) > 0.1f) transform.angles.y = glm::atan(way.x, way.z);
    }
    registry.emplace_or_replace<Task>(player, task);
}

void Server::continueTask(Client& client) {
    const entt::entity player = client.player;
    if (!registry.all_of<Task>(player)) return;
    Task task = registry.get<Task>(player);
    auto stop = [&](const std::string& problem) {
        registry.remove<Task>(player);
        say(client, problem);
    };

    // Asked again every time, because others can take things or finish it first. Nothing is used up before the end.
    if (std::string problem = goneProblem(client, task); !problem.empty()) return stop(problem);
    const std::vector<entt::entity> usable = usableItems(registry, player);
    const entt::entity goal = tooFarFrom(client, task);
    const bool isFar = goal != entt::null;
    // While he walks to a thing, the rest has to wait until he stands there: some of it can be in reach before the rest is.
    const bool onTheWay = task.walking && task.towards != entt::null;
    if (!isFar && !onTheWay)
        if (std::string problem = taskProblem(client, usable, task); !problem.empty()) return stop(problem);
    if (task.grabbing != entt::null) {
        const Item* item = registry.valid(task.grabbing) ? registry.try_get<Item>(task.grabbing) : nullptr;
        if (!item || item->count < task.count || !canReach(registry, player, task.grabbing)) return nextStep(client, task); // someone took it, but there is another
    } else if (isFar && !task.walking) {
        return nextStep(client, task); // someone moved it
    } else if (!onTheWay && !thingsToGrab(registry, player, usable, task).empty()) {
        return nextStep(client, task); // he put something away that he needs
    }

    if (task.walking && registry.get<Player>(player).speed == 0) { // he stopped, so he can be there
        if (goal != task.towards) return nextStep(client, task); // it is in reach now, or somewhere else
        auto path = isFar ? findPathTo(registry, player, goal) : findPath(registry, player, client.move.position);
        if (!path || path->empty()) return nextStep(client, task);
    }

    task.time = std::min(task.time + tickSeconds, task.seconds);
    bool ready = task.time >= task.seconds;
    if (ready && task.grabbing == entt::null && task.kind == Task::Build) ready = !isSomeoneInside(registry, task.target); // wait until he is gone
    if (!ready) {
        registry.replace<Task>(player, task);
        return;
    }
    if (task.walking) return stop("There is no way to get there");
    if (task.grabbing == entt::null) {
        registry.remove<Task>(player);
        finishTask(client, task);
        return;
    }
    if (std::string problem = grabProblem(registry, player, usable, task, {{task.grabbing, task.count}}); !problem.empty()) return stop(problem);
    const bool wasCarried = isCarried(registry, player, task.grabbing);
    entt::entity held = grab(registry, player, task, {task.grabbing, task.count});
    changed = true;
    if (held == entt::null) return stop("There is no room for it in your hands");
    if (task.kind == Task::Read) task.target = held; // one of a stack is another item than the stack was
    if (task.kind == Task::Place) {
        // He took more than one of it, and what is still waiting is about those too.
        for (Job& job : client.jobs)
            if (!wasCarried && job.task.kind == Task::Place && job.move.item == task.target) job.move.item = job.task.target = held;
        task.target = client.move.item = held;
    }
    nextStep(client, task);
}

void Server::say(const Client& client, const std::string& text) {
    Message message(MessageKind::Say);
    message.putText(text);
    send(client, message);
}

void Server::send(const Client& client, const Message& message) {
    for (const auto& [number, other] : clients)
        if (other.player == client.player) letters.push_back({number, message, true});
}

void Server::finishTask(Client& client, const Task& task) {
    const Work* work = nullptr; // what he learns from
    if (task.kind == Task::Craft) {
        const Recipe& recipe = allRecipes()[task.recipe];
        craft(registry, client.player, recipe);
        work = &recipe;
    } else if (task.kind == Task::Build) {
        work = &typeOf(registry.get<Blueprint>(task.target).id);
        finish(registry, task.target);
    } else if (task.kind == Task::Cancel) {
        cancel(registry, client.player, task.target);
    } else if (task.kind == Task::Approach) {
        Message message(MessageKind::Arrived);
        message.put(task.target);
        send(client, message);
        return;
    } else if (task.kind == Task::Chop) {
        chop(client, task.target);
        if (!registry.get<Tree>(task.target).falling) startTask(client, {Task::Chop, 0, task.target}); // the next hit
        return;
    } else if (task.kind == Task::Deliver) {
        deliver(registry, client.player, task.target, task.recipe);
        changed = true;
        if (deliverProblem(registry, client.player, usableItems(registry, client.player), task.target, task.recipe).empty())
            startTask(client, {Task::Deliver, task.recipe, task.target}); // the next material
        return;
    } else if (task.kind == Task::Move || task.kind == Task::Place) {
        moveItem(client.player, client.move);
        return;
    } else if (task.kind == Task::Read) {
        learnFromReading(registry, client.player, registry.get<Item>(task.target).id);
        client.newSkills = true;
        return; // nothing in the world is different
    } else {
        takeApart(registry, client.player, task.target);
    }
    if (work && work->skill) gain(client, *work->skill, work->experience);
    changed = true;
    if (task.kind == Task::Craft && task.repeat && taskProblem(client, usableItems(registry, client.player), task).empty())
        startTask(client, task); // the next one
}

void Server::chop(Client& client, entt::entity target) {
    Tree& tree = registry.get<Tree>(target);
    const TreeType& type = typeOf(tree.id);
    tree.direction = registry.get<Transform>(client.player).angles.y; // he looks at it
    ++tree.hits;
    changed = true;
    gain(client, type.skill, type.hitExperience);
    if (type.alsoTrains && registry.get<Skills>(client.player)[*type.alsoTrains].level < type.alsoBelow)
        gain(client, *type.alsoTrains, type.alsoExperience);
    if (tree.hits < type.hits) return;

    gain(client, type.skill, type.felledExperience);
    tree.falling = true;
    registry.remove<Collider>(target);
    registry.emplace<Falling>(target);
    entt::entity stump = registry.create(); // without a Collider, so it is in nobody's way
    registry.emplace<Prop>(stump, Prop::Stump);
    registry.emplace<Transform>(stump, Transform(registry.get<Transform>(target)));
}

void Server::moveFallingTrees() {
    for (auto [entity, tree, falling, transform] : registry.view<Tree, Falling, Transform>().each()) {
        falling.time += tickSeconds;
        if (falling.time < fallSeconds) continue;

        // What it leaves lies one after the other, along the trunk.
        glm::vec3 direction(glm::sin(tree.direction), 0, glm::cos(tree.direction));
        glm::vec3 place = transform.position;
        const float edge = mapSize / 2 - 0.5f;
        for (const Work::Part& part : typeOf(tree.id).drops)
            for (int i = 0; i < part.count; ++i) {
                place += direction * (i == 0 ? 1.1f : 1.6f);
                glm::vec3 inside(glm::clamp(place.x, -edge, edge), 0, glm::clamp(place.z, -edge, edge));
                putOnGround(registry, addItem(registry, part.item, 1), inside, tree.direction - glm::half_pi<float>()); // a log is long in x
            }
        registry.destroy(entity);
        changed = true;
    }
}

// --- Moving the world

void Server::tick() {
    for (auto& [number, client] : clients) {
        client.messages = 0;
        client.silence += tickSeconds;
        // A tick's worth of time for each tick, and a bit more, so someone who is behind can catch up.
        client.allowed = std::min(client.allowed + 1.1f * tickSeconds, 0.25f);
        while (!client.waiting.empty() && client.waiting.front().command.seconds <= client.allowed) {
            const Numbered& next = client.waiting.front();
            glm::vec3 before = registry.get<Transform>(client.player).position;
            Command command = next.command;
            const Task* task = registry.try_get<Task>(client.player);
            if (command.automatic && !(task && task->walking)) command.walk = {0, 0}; // that Task was stopped or is done
            stepPlayer(registry, client.player, command);
            // Walking with a heavy load makes strong: one point for each unit, up to two with the most he can carry.
            // Walking also trains perception, and looking around does it more. Who runs doesn't notice much.
            // It is about how far he really got, so pushing against a wall doesn't count, and neither do jumps.
            if (!registry.all_of<Vault>(client.player)) {
                float load = burden(registry, client.player);
                float walked = glm::distance(before, registry.get<Transform>(client.player).position);
                if (load > 0) gain(client, strengthSkill(), (1 + load) * walked);
                if (!registry.get<Player>(client.player).running) gain(client, perceptionSkill(), (command.look ? 1.0f : 0.3f) * walked);
            }
            if ((command.walk != glm::vec2(0) && !command.automatic) || command.vault) stopAll(client);
            client.allowed -= next.command.seconds;
            client.time += next.command.seconds;
            client.lastDone = next.number;
            client.waiting.pop_front();
        }
        continueTask(client);
        startNext(client);
    }
    moveFallingTrees();
    if (changed) sendWorld();
    if (++ticks % 10 == 0) sendSkills(); // twice per second is enough for a bar that fills up
    sendMoves();
}

void Server::gain(Client& client, SkillId skill, float experience) {
    if (experience <= 0) return;
    client.newSkills = true;
    if (!addExperience(registry, client.player, skill, experience)) return;
    learnFromSkills(registry, client.player);
    changed = true; // his limits can be higher now
}

void Server::sendSkills() {
    for (auto& [number, client] : clients) {
        if (!client.newSkills) continue;
        client.newSkills = false;
        Message message(MessageKind::Skills);
        for (const Skills::Skill& skill : registry.get<Skills>(client.player).list) {
            message.put(skill.level);
            message.put(skill.experience);
        }
        const std::set<std::string>& known = registry.get<Known>(client.player).ids;
        message.put(int(known.size()));
        for (const std::string& id : known) message.putText(id);
        letters.push_back({number, message, true});
    }
}

void Server::sendWorld() {
    for (const auto& [number, client] : clients) {
        Message message(MessageKind::World);
        message.put(client.player); // which one is you
        writeWorld(message, registry);
        letters.push_back({number, message, true});
    }
    changed = false;
}

void Server::sendMoves() {
    Message message(MessageKind::Moves);
    message.put(int(clients.size()));
    for (const auto& [number, client] : clients) {
        message.put(client.player);
        message.put(client.lastDone);
        message.put(client.time);
        message.put(stateOf(registry, client.player));
        const Task* task = registry.try_get<Task>(client.player);
        Task shown = task ? *task : Task{};
        shown.waiting = int(client.jobs.size());
        message.put(shown);
    }
    for (const auto& [number, client] : clients) letters.push_back({number, message, false});
}

std::vector<Server::Letter> Server::takeLetters() { return std::exchange(letters, {}); }
