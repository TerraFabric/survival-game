#include "server.h"
#include "map.h"
#include "shared/building.h"
#include "shared/components.h"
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

bool Server::join(int client, const std::string& name) {
    if (int(clients.size()) >= maxPlayers) return false;
    int number = 1; // the first one that is free
    auto isTaken = [&](const auto& pair) { return pair.second.playerNumber == number; };
    while (std::any_of(clients.begin(), clients.end(), isTaken)) ++number;
    clients[client] = {addPlayer(number, name), number};
    changed = true;
    return true;
}

static void destroyWithContents(entt::registry& registry, entt::entity entity) {
    if (const Container* container = registry.try_get<Container>(entity))
        for (entt::entity item : std::vector(container->items)) destroyWithContents(registry, item);
    registry.destroy(entity);
}

// Everything he carries goes with him. When games can be saved, it can wait for him to come back.
void Server::leave(int client) {
    auto found = clients.find(client);
    if (found == clients.end()) return; // he was never let in
    entt::entity player = found->second.player;
    for (entt::entity container : std::vector(registry.get<Carrier>(player).containers)) destroyWithContents(registry, container);
    registry.destroy(player);
    clients.erase(found);
    changed = true;
}

// Only letters that everyone can draw, and not too many. Without any, he gets a number.
static std::string cleanName(const std::string& wanted, int number) {
    const size_t longest = 16;
    std::string name;
    for (char letter : wanted)
        if (letter >= ' ' && letter <= '~' && name.size() < longest && !(name.empty() && letter == ' ')) name += letter;
    return name.empty() ? "Player " + std::to_string(number) : name;
}

entt::entity Server::addPlayer(int number, const std::string& name) {
    entt::entity player = registry.create();
    int place = number - 1; // next to each other, in two rows
    registry.emplace<Transform>(player, glm::vec3(0.9f * (place % 4), 0, -0.9f * (place / 4)));
    registry.emplace<Player>(player).name = cleanName(name, number);
    registry.emplace<Collider>(player, Collider{.radius = 0.3f, .moves = true});
    registry.emplace<Skills>(player);
    registry.emplace<Known>(player);
    learnFromSkills(registry, player);

    const float noLimit = 1000;
    entt::entity hands = registry.create();
    registry.emplace<Container>(hands, "Hands", noLimit, Size::Bulky, true);
    registry.emplace<Carrier>(player).containers.push_back(hands);

    wear(registry, player, addItem(registry, findItem("jeans"), 1));
    entt::entity backpack = addItem(registry, findItem("backpack"), 1);
    wear(registry, player, backpack);
    putInside(registry, player, addItem(registry, findItem("food"), 2), backpack);
    return player;
}

// --- What the clients send

// Anyone can send anything, so nothing is used before it is checked. A message never says who it is from:
// we know that from the connection, so nobody can send one for another player.
bool Server::receive(int number, Message message) {
    auto found = clients.find(number);
    if (found == clients.end()) return true; // he was just sent away
    Client& client = found->second;
    if (++client.messages > 1000) return false; // a normal game sends a few, or some hundreds after we were busy

    MessageKind kind = message.get<MessageKind>();
    if (kind == MessageKind::Commands) return receiveCommands(client, message);
    if (kind == MessageKind::Task) {
        Task task = message.get<Task>();
        if (!message.isAllRead() || task.kind < Task::None || task.kind > Task::Chop) return false;
        if (task.kind == Task::Craft && (task.recipe < 0 || task.recipe >= int(allRecipes().size()))) return false;
        startTask(client.player, task);
        return true;
    }
    if (kind == MessageKind::Build) {
        BuildAction action = message.get<BuildAction>();
        if (!message.isAllRead() || action.kind < BuildAction::Place || action.kind > BuildAction::Cancel) return false;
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
    perform(client.player, action);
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
        command.walk = glm::sign(command.walk); // -1, 0 or 1, as the keys give. Strange numbers become 0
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

// Things can have changed since he asked, so this is no reason to send him away. It just doesn't happen.
void Server::perform(entt::entity player, const ItemAction& action) {
    if (!registry.valid(action.item) || !registry.all_of<Item>(action.item) || !canReach(registry, player, action.item)) return;

    if (action.kind == ItemAction::Read) {
        startTask(player, {Task::Read, 0, action.item});
        return;
    }
    if (action.kind == ItemAction::Put) {
        if (!registry.valid(action.container) || !registry.all_of<Container>(action.container)) return;
        if (canOpen(registry, player, action.container)) putInside(registry, player, action.item, action.container);
    } else if (action.kind == ItemAction::Wear) {
        wear(registry, player, action.item);
    } else if (action.kind == ItemAction::Place) {
        glm::vec3 position = action.position;
        position.y = surfaceUnder(registry, position);
        if (!placeItemProblem(registry, player, position).empty()) return;
        placeItem(registry, action.item, action.count, position, action.angle);
    } else if (!registry.all_of<Transform>(action.item)) { // not on the ground yet
        drop(registry, player, action.item);
    }
    changed = true;
}

void Server::build(entt::entity player, const BuildAction& action) {
    if (action.kind == BuildAction::Place) {
        Transform place = placeOnGrid(action.position, action.turns);
        BuildingId id = BuildingId(action.building);
        if (!knows(registry, player, typeOf(id)) || !placeProblem(registry, player, id, place).empty()) return;
        addBlueprint(registry, id, place, player);
    } else {
        if (!registry.valid(action.target) || !registry.all_of<Blueprint>(action.target) || !isInReach(registry, player, action.target)) return;
        if (action.kind == BuildAction::Deliver) deliver(registry, player, action.target);
        else cancel(registry, player, action.target);
    }
    changed = true;
}

// --- Things that take time

bool Server::canDo(entt::entity player, const Task& task) const {
    if (task.kind == Task::Craft) return canCraft(registry, player, usableItems(registry, player), allRecipes()[task.recipe]);
    if (!registry.valid(task.target)) return false;
    if (task.kind == Task::Chop) return registry.all_of<Tree>(task.target) && chopProblem(registry, player, task.target).empty();
    if (task.kind == Task::Read) {
        const Item* item = registry.try_get<Item>(task.target);
        return item && canReach(registry, player, task.target) && teachesSomethingNew(registry, player, item->id);
    }
    if (task.kind == Task::Build) return registry.all_of<Blueprint>(task.target) && buildProblem(registry, player, task.target).empty();
    return registry.all_of<Building>(task.target) && takeApartProblem(registry, player, task.target).empty();
}

void Server::startTask(entt::entity player, Task task) {
    const Task* now = registry.try_get<Task>(player);
    if (now && now->kind == Task::Chop && task.kind == Task::Chop && now->target == task.target) return; // another click changes nothing
    registry.remove<Task>(player); // also when he only wants to stop
    if (task.kind == Task::None || registry.all_of<Vault>(player) || !canDo(player, task)) return;
    if (task.kind == Task::Build && isSomeoneInside(registry, task.target)) return;

    task.time = 0;
    if (task.kind == Task::Craft) task.seconds = allRecipes()[task.recipe].seconds;
    else if (task.kind == Task::Build) task.seconds = typeOf(registry.get<Blueprint>(task.target).id).seconds;
    else if (task.kind == Task::Read) task.seconds = readingSeconds(registry.get<Item>(task.target).id);
    else if (task.kind == Task::Chop) {
        const Tree& tree = registry.get<Tree>(task.target);
        task.seconds = chopSeconds(registry, player, typeOf(tree.id));
        Transform& transform = registry.get<Transform>(player);
        glm::vec3 way = registry.get<Transform>(task.target).position - transform.position;
        transform.angles.y = glm::atan(way.x, way.z); // look at it
    }
    else task.seconds = takeApartSeconds(typeOf(registry.get<Building>(task.target).id));
    registry.emplace<Task>(player, task);
}

void Server::continueTask(Client& client) {
    if (!registry.all_of<Task>(client.player)) return;
    Task task = registry.get<Task>(client.player);
    task.time = std::min(task.time + tickSeconds, task.seconds);

    // Asked again every time, because others can take things or finish it first. Nothing is used up before the end.
    bool stop = !canDo(client.player, task);
    bool ready = task.time >= task.seconds;
    if (task.kind == Task::Build && !stop && ready) ready = !isSomeoneInside(registry, task.target); // wait until he is gone
    if (stop || ready) registry.remove<Task>(client.player);
    else registry.replace<Task>(client.player, task);
    if (!stop && ready) finishTask(client, task);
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
    } else if (task.kind == Task::Chop) {
        chop(client, task.target);
        startTask(client.player, {Task::Chop, 0, task.target}); // the next hit, unless it falls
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
        // A tick's worth of time for each tick, and a bit more, so someone who is behind can catch up.
        client.allowed = std::min(client.allowed + 1.1f * tickSeconds, 0.25f);
        while (!client.waiting.empty() && client.waiting.front().command.seconds <= client.allowed) {
            const Numbered& next = client.waiting.front();
            glm::vec3 before = registry.get<Transform>(client.player).position;
            stepPlayer(registry, client.player, next.command);
            // Walking with a heavy load makes strong: one point for each unit, up to two with the most he can carry.
            // It is about how far he really got, so pushing against a wall doesn't count, and neither do jumps.
            float load = burden(registry, client.player);
            if (load > 0 && !registry.all_of<Vault>(client.player))
                gain(client, strengthSkill(), (1 + load) * glm::distance(before, registry.get<Transform>(client.player).position));
            if (next.command.walk != glm::vec2(0) || next.command.vault) registry.remove<Task>(client.player);
            client.allowed -= next.command.seconds;
            client.time += next.command.seconds;
            client.lastDone = next.number;
            client.waiting.pop_front();
        }
        continueTask(client);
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
        message.put(task ? *task : Task{});
    }
    for (const auto& [number, client] : clients) letters.push_back({number, message, false});
}

std::vector<Server::Letter> Server::takeLetters() { return std::exchange(letters, {}); }
