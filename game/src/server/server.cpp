#include "server.h"
#include "map.h"
#include "shared/components.h"
#include "shared/items.h"
#include "shared/player.h"
#include "shared/world_message.h"
#include <algorithm>
#include <cmath>
#include <engine/physics/collider.h>
#include <engine/scene/components.h>

Server::Server() { buildMap(registry); }

// --- Coming and going

bool Server::join(int client) {
    if (int(clients.size()) >= maxPlayers) return false;
    int number = 1; // the first one that is free
    auto isTaken = [&](const auto& pair) { return pair.second.playerNumber == number; };
    while (std::any_of(clients.begin(), clients.end(), isTaken)) ++number;
    clients[client] = {addPlayer(number), number};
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

entt::entity Server::addPlayer(int number) {
    entt::entity player = registry.create();
    int place = number - 1; // next to each other, in two rows
    registry.emplace<Transform>(player, glm::vec3(0.9f * (place % 4), 0, -0.9f * (place / 4)));
    registry.emplace<Player>(player).name = "Player " + std::to_string(number);
    registry.emplace<Collider>(player, Collider{.radius = 0.3f, .moves = true});

    const float noLimit = 1000;
    entt::entity hands = registry.create();
    registry.emplace<Container>(hands, "Hands", noLimit, Size::Bulky, true);
    registry.emplace<Carrier>(player).containers.push_back(hands);

    entt::entity jeans = addItem(registry, ItemId::Jeans, 1);
    registry.emplace<Container>(jeans, "Jeans", 1.0f, Size::Small);
    registry.emplace<Wearable>(jeans, Slot::Legs);
    wear(registry, player, jeans);

    entt::entity backpack = addItem(registry, ItemId::Backpack, 1);
    registry.emplace<Container>(backpack, "Backpack", 12.0f, Size::Medium).items = {addItem(registry, ItemId::Food, 2)};
    registry.emplace<Wearable>(backpack, Slot::Back);
    wear(registry, player, backpack);
    return player;
}

// --- What the clients send

// A client can send anything, also by mistake, so nothing is used before it is checked.
void Server::receive(int number, Message message) {
    auto found = clients.find(number);
    if (found == clients.end()) return;
    MessageKind kind = message.get<MessageKind>();
    if (kind == MessageKind::Commands) {
        receiveCommands(found->second, message);
    } else if (kind == MessageKind::Item) {
        ItemAction action = message.get<ItemAction>();
        if (!message.broken()) perform(found->second.player, action);
    }
}

void Server::receiveCommands(Client& client, Message& message) {
    // Each message repeats the commands that we have not answered yet, in case the one before it got lost.
    unsigned number = message.get<unsigned>();
    for (int left = message.get<unsigned char>(); left > 0; --left, ++number) {
        Command command = message.get<Command>();
        if (message.broken()) return;
        if (number <= client.lastReceived) continue;
        if (!std::isfinite(command.walk.x) || !std::isfinite(command.walk.y)) command.walk = {0, 0};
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
}

void Server::perform(entt::entity player, const ItemAction& action) {
    if (!registry.valid(action.item) || !registry.all_of<Item>(action.item) || !canReach(registry, player, action.item)) return;

    if (action.kind == ItemAction::Put) {
        if (!registry.valid(action.container) || !registry.all_of<Container>(action.container)) return;
        if (canOpen(registry, player, action.container)) putInside(registry, player, action.item, action.container);
    } else if (action.kind == ItemAction::Wear) {
        wear(registry, player, action.item);
    } else if (!registry.all_of<Transform>(action.item)) { // not on the ground yet
        // Around the player, each at another angle, so they don't all lie on one spot.
        float angle = float(entt::to_integral(action.item) % 100) * 2.4f;
        glm::vec3 place = registry.get<Transform>(player).position + 0.8f * glm::vec3(glm::sin(angle), 0, glm::cos(angle));
        float edge = mapSize / 2 - 0.5f;
        putOnGround(registry, action.item, {std::clamp(place.x, -edge, edge), 0, std::clamp(place.z, -edge, edge)}, angle);
    }
    changed = true;
}

// --- Moving the world

void Server::tick() {
    for (auto& [number, client] : clients) {
        // A tick's worth of time for each tick, and a bit more, so someone who is behind can catch up.
        client.allowed = std::min(client.allowed + 1.1f * tickSeconds, 0.25f);
        while (!client.waiting.empty() && client.waiting.front().command.seconds <= client.allowed) {
            const Numbered& next = client.waiting.front();
            stepPlayer(registry, client.player, next.command);
            client.allowed -= next.command.seconds;
            client.time += next.command.seconds;
            client.lastDone = next.number;
            client.waiting.pop_front();
        }
    }
    if (changed) sendWorld();
    sendMoves();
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
    }
    for (const auto& [number, client] : clients) letters.push_back({number, message, false});
}

std::vector<Server::Letter> Server::takeLetters() { return std::exchange(letters, {}); }
