#include "world_message.h"
#include "appearance.h"
#include "clothes.h"
#include "components.h"
#include "items.h"
#include "building.h"
#include "lamps.h"
#include "plants.h"
#include "trees.h"
#include "zombies.h"
#include <algorithm>
#include <engine/physics/collider.h>
#include <engine/scene/components.h>
#include <unordered_set>

// Writing and reading are next to each other, because they have to match.

// A component of plain data, if the entity has it.
template <typename Part>
static void putPart(Message& message, const entt::registry& registry, entt::entity entity) {
    const Part* part = registry.try_get<Part>(entity);
    message.put(part != nullptr);
    if (part) message.put(*part);
}

template <typename Part>
static void getPart(Message& message, entt::registry& registry, entt::entity entity) {
    if (message.get<bool>()) registry.emplace_or_replace<Part>(entity, message.get<Part>());
    else registry.remove<Part>(entity);
}

static void putList(Message& message, const std::vector<entt::entity>& list) {
    message.put(int(list.size()));
    for (entt::entity entity : list) message.put(entity);
}

void writeWorld(Message& message, entt::registry& registry) {
    for (auto [entity] : registry.storage<entt::entity>().each()) {
        message.put(true); // here comes another one
        message.put(entity);
        putPart<Prop>(message, registry, entity);
        putPart<Building>(message, registry, entity);
        putPart<Tree>(message, registry, entity);
        putPart<Plant>(message, registry, entity);
        putPart<Collider>(message, registry, entity);
        putPart<Item>(message, registry, entity);
        putPart<Wearable>(message, registry, entity);
        putPart<Lamp>(message, registry, entity);
        putPart<Durability>(message, registry, entity);
        putPart<Clothing>(message, registry, entity);
        putPart<Door>(message, registry, entity);
        putPart<Zombie>(message, registry, entity);
        putPart<Appearance>(message, registry, entity);
        message.put(registry.all_of<Vaultable>(entity));
        message.put(registry.all_of<Corpse>(entity));

        const Blueprint* blueprint = registry.try_get<Blueprint>(entity);
        message.put(blueprint != nullptr);
        if (blueprint) {
            message.put(blueprint->id);
            message.put(blueprint->builder);
            for (int count : blueprint->delivered) message.put(count); // as many as its type has materials
        }

        const Player* player = registry.try_get<Player>(entity);
        message.put(player != nullptr);
        if (player) {
            message.putText(player->name);
            message.put(player->number);
            message.put(registry.get<Carrier>(entity).strength);
            message.put(registry.get<Carrier>(entity).fitness);
            putList(message, registry.get<Carrier>(entity).containers);
        }
        const Belongings* belongings = registry.try_get<Belongings>(entity);
        message.put(belongings != nullptr);
        if (belongings) putList(message, belongings->items);
        putPart<Transform>(message, registry, entity);

        const Container* container = registry.try_get<Container>(entity);
        message.put(container != nullptr);
        if (container) {
            message.putText(container->name);
            message.put(container->maxWeight);
            message.put(container->largest);
            message.put(container->hands);
            putList(message, container->items);
        }
    }
    message.put(false);
}

// A strange host must not make us read outside of the list.
static BuildingId checked(BuildingId id) { return int(id) >= 0 && int(id) < buildingTypeCount() ? id : BuildingId(0); }

void WorldCopy::read(Message& message) {
    auto getList = [&] {
        std::vector<entt::entity> list; // they can come before the entity itself, so make those already
        for (int left = message.get<int>(); left > 0 && !message.broken(); --left) list.push_back(findOrMake(message.get<entt::entity>()));
        return list;
    };

    std::unordered_set<entt::entity> there;
    while (message.get<bool>()) {
        entt::entity serverId = message.get<entt::entity>();
        entt::entity entity = findOrMake(serverId);
        there.insert(serverId);
        getPart<Prop>(message, registry, entity);
        getPart<Building>(message, registry, entity);
        if (Building* building = registry.try_get<Building>(entity)) building->id = checked(building->id);
        getPart<Tree>(message, registry, entity);
        if (Tree* tree = registry.try_get<Tree>(entity)) // the same as for the items below
            if (int(tree->id) < 0 || int(tree->id) >= treeTypeCount()) tree->id = TreeId(0);
        getPart<Plant>(message, registry, entity);
        if (Plant* plant = registry.try_get<Plant>(entity))
            if (int(plant->id) < 0 || int(plant->id) >= plantTypeCount()) plant->id = PlantId(0);
        getPart<Collider>(message, registry, entity);
        getPart<Item>(message, registry, entity);
        if (Item* item = registry.try_get<Item>(entity)) { // a strange host must not make us read outside of a list
            if (int(item->id) < 0 || int(item->id) >= itemTypeCount()) item->id = ItemId(0);
            item->count = std::max(item->count, 1);
            if (itemTypeCount() == 0) registry.remove<Item>(entity); // not even the first one exists
        }
        getPart<Wearable>(message, registry, entity);
        getPart<Lamp>(message, registry, entity);
        if (Lamp* lamp = registry.try_get<Lamp>(entity)) lamp->left = lamp->left > 0 ? std::min(lamp->left, 1e6f) : 0; // also when it is not a number
        getPart<Durability>(message, registry, entity);
        getPart<Clothing>(message, registry, entity);
        if (Clothing* clothing = registry.try_get<Clothing>(entity)) {
            for (float* value : {&clothing->dirt, &clothing->blood}) *value = *value > 0 ? std::min(*value, 1.0f) : 0; // also when it is not a number
            if (!registry.all_of<Item>(entity) || !registry.get<Item>(entity).type().garment) registry.remove<Clothing>(entity);
        }
        getPart<Door>(message, registry, entity);
        if (registry.all_of<Building>(entity)) setBlocks(registry, entity);
        getPart<Zombie>(message, registry, entity);
        if (Zombie* zombie = registry.try_get<Zombie>(entity))
            if (int(zombie->id) < 0 || int(zombie->id) >= zombieTypeCount()) zombie->id = ZombieId(0);
        getPart<Appearance>(message, registry, entity);
        if (Appearance* appearance = registry.try_get<Appearance>(entity); appearance && !isValid(*appearance)) *appearance = {};
        if (message.get<bool>()) registry.emplace_or_replace<Vaultable>(entity);
        if (message.get<bool>()) registry.emplace_or_replace<Corpse>(entity);

        if (message.get<bool>()) {
            Blueprint blueprint{checked(message.get<BuildingId>())};
            blueprint.builder = message.get<int>();
            for (size_t i = 0; i < typeOf(blueprint.id).materials.size(); ++i) blueprint.delivered.push_back(message.get<int>());
            registry.emplace_or_replace<Blueprint>(entity, blueprint);
        } else {
            registry.remove<Blueprint>(entity); // it can have been built
        }

        bool isPlayer = message.get<bool>();
        if (isPlayer) {
            Player& player = registry.get_or_emplace<Player>(entity);
            player.name = message.getText();
            player.number = message.get<int>();
            Carrier& carrier = registry.get_or_emplace<Carrier>(entity);
            carrier.strength = message.get<float>();
            carrier.fitness = message.get<float>();
            carrier.containers = getList();
        }
        if (message.get<bool>()) registry.emplace_or_replace<Belongings>(entity, getList());
        else registry.remove<Belongings>(entity);
        // Players and zombies that we know already move with the Moves messages, so this would only pull them back.
        const bool isZombie = registry.all_of<Zombie>(entity) && !registry.all_of<Corpse>(entity);
        if ((isPlayer || isZombie) && registry.all_of<Transform>(entity)) {
            if (message.get<bool>()) message.get<Transform>();
        } else {
            getPart<Transform>(message, registry, entity);
        }

        if (message.get<bool>()) {
            Container container;
            container.name = message.getText();
            container.maxWeight = message.get<float>();
            container.largest = std::clamp(message.get<Size>(), Size::Small, Size::Bulky);
            container.hands = message.get<bool>();
            container.items = getList();
            registry.emplace_or_replace<Container>(entity, std::move(container));
        }
    }

    // What the server no longer has is gone.
    std::erase_if(ours, [&](const auto& pair) {
        if (there.contains(pair.first)) return false;
        registry.destroy(pair.second);
        return true;
    });
}

entt::entity WorldCopy::find(entt::entity serverId) const {
    auto found = ours.find(serverId);
    return found == ours.end() ? entt::entity(entt::null) : found->second;
}

entt::entity WorldCopy::findOrMake(entt::entity serverId) {
    entt::entity entity = find(serverId);
    if (entity != entt::null) return entity;
    entity = registry.create();
    registry.emplace<ServerId>(entity, serverId);
    ours[serverId] = entity;
    return entity;
}
