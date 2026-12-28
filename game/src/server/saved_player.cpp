#include "saved_player.h"
#include "shared/components.h"
#include "shared/items.h"
#include "shared/message.h"
#include "shared/movement.h"
#include <algorithm>
#include <engine/physics/collider.h>
#include <engine/scene/components.h>
#include <glm/gtc/constants.hpp>

SavedPlayer newPlayer(int number) {
    SavedPlayer player;
    player.number = number;
    player.name = "Player " + std::to_string(number); // until he chooses one
    int place = (number - 1) % maxPlayers; // next to each other, in two rows
    player.position = glm::vec3(0.9f * (place % 4), 0, -0.9f * (place / 4));
    player.worn = {{"backpack", 1, {{"water_bottle"}, {"crackers"}}}}; // his clothes come with his profession
    return player;
}

// --- From the world

SavedItem saveItem(const entt::registry& registry, entt::entity entity) {
    const Item& item = registry.get<Item>(entity);
    SavedItem saved{item.type().id, item.count};
    if (const Container* container = registry.try_get<Container>(entity))
        for (entt::entity inside : container->items) saved.inside.push_back(saveItem(registry, inside));
    if (const Lamp* lamp = registry.try_get<Lamp>(entity)) saved.lamp = *lamp;
    if (const Durability* durability = registry.try_get<Durability>(entity)) saved.durability = *durability;
    if (const Clothing* clothing = registry.try_get<Clothing>(entity)) saved.clothing = *clothing;
    return saved;
}

SavedPlayer savePlayer(const entt::registry& registry, entt::entity player) {
    SavedPlayer saved;
    saved.number = registry.get<Player>(player).number;
    saved.name = registry.get<Player>(player).name;
    const Vault* vault = registry.try_get<Vault>(player);
    saved.position = vault ? vault->to : registry.get<Transform>(player).position; // not in the middle of a jump
    saved.angle = registry.get<Transform>(player).angles.y;
    for (entt::entity container : registry.get<Carrier>(player).containers) {
        if (!registry.get<Container>(container).hands) saved.worn.push_back(saveItem(registry, container));
        else for (entt::entity held : registry.get<Container>(container).items) saved.hands.push_back(saveItem(registry, held));
    }
    saved.profession = registry.get<Profession>(player);
    saved.look = registry.get<Appearance>(player);
    saved.skills = registry.get<Skills>(player);
    saved.known = registry.get<Known>(player);
    saved.condition = registry.get<Condition>(player);
    saved.health = registry.get<Health>(player);
    return saved;
}

static void destroyWithContents(entt::registry& registry, entt::entity entity) {
    if (const Container* container = registry.try_get<Container>(entity))
        for (entt::entity item : std::vector(container->items)) destroyWithContents(registry, item);
    registry.destroy(entity);
}

void removePlayer(entt::registry& registry, entt::entity player) {
    for (entt::entity container : std::vector(registry.get<Carrier>(player).containers)) destroyWithContents(registry, container);
    registry.destroy(player);
}

// --- Back into the world

entt::entity restoreItem(entt::registry& registry, const SavedItem& saved) {
    entt::entity item = addItem(registry, findItem(saved.id), saved.count);
    if (saved.lamp && registry.all_of<Lamp>(item)) registry.emplace_or_replace<Lamp>(item, *saved.lamp);
    if (saved.clothing && registry.all_of<Clothing>(item)) registry.replace<Clothing>(item, *saved.clothing);
    if (Durability* durability = registry.try_get<Durability>(item); durability && saved.durability) // a new one has the most
        *durability = {std::clamp(saved.durability->left, 1, durability->left), std::clamp(saved.durability->sharp, 0, durability->sharp), saved.durability->repaired,
                       durability->head > 0 ? std::clamp(saved.durability->head, 1, durability->head) : 0};
    if (!registry.all_of<Container>(item)) return item; // the data files can have changed since it was saved
    for (const SavedItem& inside : saved.inside) {
        entt::entity entity = restoreItem(registry, inside);
        registry.get<Container>(item).items.push_back(entity);
    }
    return item;
}

// In bigger and bigger circles around where he was.
static glm::vec3 freePlace(entt::registry& registry, entt::entity player, glm::vec3 wanted) {
    if (isFree(registry, player, wanted)) return wanted;
    for (float distance = 0.5f; distance < 10; distance += 0.5f)
        for (int i = 0; i < 16; ++i) {
            float angle = glm::two_pi<float>() / 16 * float(i);
            glm::vec3 place = clampToMap(wanted + distance * glm::vec3(glm::sin(angle), 0, glm::cos(angle)));
            if (isFree(registry, player, place)) return place;
        }
    return wanted;
}

// Everything about him, and where he is.
static void fill(entt::registry& registry, entt::entity player, const SavedPlayer& saved) {
    glm::vec3 position = freePlace(registry, player, saved.position);
    registry.emplace_or_replace<Transform>(player, position, glm::vec3(0, saved.angle, 0));

    const float noLimit = 1000;
    entt::entity hands = registry.create();
    std::vector<entt::entity> held;
    for (const SavedItem& item : saved.hands) held.push_back(restoreItem(registry, item));
    std::vector<entt::entity> containers{hands};
    for (const SavedItem& worn : saved.worn) {
        const entt::entity item = restoreItem(registry, worn);
        (registry.all_of<Container, Wearable>(item) ? containers : held).push_back(item); // maybe he can no longer wear it
    }
    registry.emplace<Container>(hands, "Hands", noLimit, Size::Bulky, true, held);
    registry.emplace_or_replace<Carrier>(player).containers = containers;

    registry.emplace_or_replace<Profession>(player, saved.profession);
    registry.emplace_or_replace<Appearance>(player, saved.look);
    registry.emplace_or_replace<Skills>(player, saved.skills);
    registry.emplace_or_replace<Known>(player, saved.known);
    registry.emplace_or_replace<Condition>(player, saved.condition);
    registry.emplace_or_replace<Health>(player, saved.health);
    registry.get<Player>(player).dead = saved.health.whole <= 0;
    registry.get<Collider>(player).solid = saved.health.whole > 0;
    applyStrength(registry, player);
    applyCondition(registry, player);
    learnFromSkills(registry, player);
}

entt::entity restorePlayer(entt::registry& registry, const SavedPlayer& saved) {
    entt::entity player = registry.create();
    registry.emplace<Player>(player, saved.name, saved.number);
    registry.emplace<Collider>(player, Collider{.radius = 0.3f, .moves = true});
    fill(registry, player, saved);
    return player;
}

entt::entity addCorpse(entt::registry& registry, const Transform& place, const std::string& name, const Appearance& look, const std::vector<entt::entity>& items) {
    const float mostWeight = 50; // kg, for who wants to hide something in there. What he had always fits
    const entt::entity corpse = registry.create();
    registry.emplace<Corpse>(corpse);
    registry.emplace<Appearance>(corpse, look);
    registry.emplace<Transform>(corpse, place);
    registry.emplace<Container>(corpse, name, mostWeight, Size::Bulky, false, items);
    return corpse;
}

entt::entity leaveBody(entt::registry& registry, entt::entity player) {
    std::vector<entt::entity> items;
    std::vector<entt::entity>& containers = registry.get<Carrier>(player).containers;
    for (entt::entity container : containers) {
        Container& inside = registry.get<Container>(container);
        if (!inside.hands) items.push_back(container); // with everything in it
        else items.insert(items.end(), inside.items.begin(), inside.items.end()), inside.items.clear();
    }
    std::erase_if(containers, [&](entt::entity container) { return !registry.get<Container>(container).hands; });
    const Appearance look = registry.get<Appearance>(player); // a copy, because the body gets one too
    const Transform place = registry.get<Transform>(player);
    return addCorpse(registry, place, "Body of " + registry.get<Player>(player).name, look, items);
}

void startAgain(entt::registry& registry, entt::entity player) {
    const std::vector<entt::entity> left = registry.get<Carrier>(player).containers;
    if (left.size() > 1 || !registry.get<Container>(left[0]).items.empty()) leaveBody(registry, player); // from a file that is older than the bodies
    destroyWithContents(registry, left[0]); // the hands
    fill(registry, player, newPlayer(registry.get<Player>(player).number));
}
