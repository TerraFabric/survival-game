#include "server.h"
#include "map.h"
#include "shared/components.h"
#include "shared/crafting.h"
#include "shared/items.h"
#include "shared/player.h"
#include "shared/world_message.h"
#include <algorithm>
#include <cmath>
#include <engine/physics/collider.h>
#include <engine/scene/components.h>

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
    if (kind == MessageKind::Craft) {
        int recipe = message.get<int>();
        if (!message.isAllRead() || recipe < stopCrafting || recipe >= int(allRecipes().size())) return false;
        startCrafting(client.player, recipe);
        return true;
    }
    if (kind != MessageKind::Item) return false;
    ItemAction action = message.get<ItemAction>();
    if (!message.isAllRead() || action.kind < ItemAction::Put || action.kind > ItemAction::Drop) return false;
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

    if (action.kind == ItemAction::Put) {
        if (!registry.valid(action.container) || !registry.all_of<Container>(action.container)) return;
        if (canOpen(registry, player, action.container)) putInside(registry, player, action.item, action.container);
    } else if (action.kind == ItemAction::Wear) {
        wear(registry, player, action.item);
    } else if (!registry.all_of<Transform>(action.item)) { // not on the ground yet
        drop(registry, player, action.item);
    }
    changed = true;
}

// Checked now, and again when it is finished, because others can take things in the meantime.
void Server::startCrafting(entt::entity player, int number) {
    registry.remove<Crafting>(player); // also when he wants to stop
    if (number == stopCrafting || registry.all_of<Vault>(player)) return;
    if (canCraft(registry, player, usableItems(registry, player), allRecipes()[number])) registry.emplace<Crafting>(player, number);
}

void Server::continueCrafting(Client& client) {
    Crafting* crafting = registry.try_get<Crafting>(client.player);
    if (!crafting) return;
    crafting->time += tickSeconds;
    const Recipe& recipe = allRecipes()[crafting->recipe];
    if (crafting->time < recipe.seconds) return;
    registry.remove<Crafting>(client.player);
    if (!craft(registry, client.player, recipe)) return; // nothing is used up before this
    if (recipe.skill) gain(client, *recipe.skill, recipe.experience);
    changed = true;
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
            if (next.command.walk != glm::vec2(0) || next.command.vault) registry.remove<Crafting>(client.player);
            client.allowed -= next.command.seconds;
            client.time += next.command.seconds;
            client.lastDone = next.number;
            client.waiting.pop_front();
        }
        continueCrafting(client);
    }
    if (changed) sendWorld();
    if (++ticks % 10 == 0) sendSkills(); // twice per second is enough for a bar that fills up
    sendMoves();
}

void Server::gain(Client& client, SkillId skill, float experience) {
    if (experience <= 0) return;
    client.newSkills = true;
    if (addExperience(registry, client.player, skill, experience)) changed = true; // his limits can be higher now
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
        const Crafting* crafting = registry.try_get<Crafting>(client.player);
        message.put(crafting ? *crafting : Crafting{stopCrafting});
    }
    for (const auto& [number, client] : clients) letters.push_back({number, message, false});
}

std::vector<Server::Letter> Server::takeLetters() { return std::exchange(letters, {}); }
