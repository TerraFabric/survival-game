#include "server.h"
#include "map.h"
#include "shared/components.h"
#include "shared/items.h"
#include "shared/movement.h"
#include "shared/vault.h"
#include <algorithm>
#include <engine/physics/collider.h>
#include <engine/scene/components.h>

Server::Server(entt::registry& registry) : registry(registry) { buildMap(registry); }

entt::entity Server::addPlayer() {
    entt::entity player = registry.create();
    registry.emplace<Transform>(player);
    registry.emplace<Player>(player);
    registry.emplace<Controls>(player);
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

void Server::setControls(entt::entity player, Controls controls) {
    Controls& current = registry.get<Controls>(player);
    controls.vault |= current.vault; // a press must not get lost when more than one message comes before the next tick
    current = controls;
}

void Server::ask(entt::entity player, ItemAction action) { requests.push_back({player, action}); }

// A client can ask for anything, so check all of it here again.
void Server::perform(const Request& request) {
    auto [player, action] = request;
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
}

void Server::tick() {
    for (const Request& request : requests) perform(request);
    requests.clear();

    startVault(registry);
    vault(registry, tickSeconds);
    movePlayers(registry, tickSeconds); // after vault, so whoever lands can walk on right away
    collide(registry);
    keepPlayersOnMap(registry);
    for (auto [entity, controls] : registry.view<Controls>().each()) controls.vault = false; // used up
}
