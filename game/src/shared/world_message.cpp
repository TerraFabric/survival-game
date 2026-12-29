#include "world_message.h"
#include "appearance.h"
#include "clothes.h"
#include "components.h"
#include "items.h"
#include "building.h"
#include "ground.h"
#include "lamps.h"
#include "plants.h"
#include "trees.h"
#include "zombies.h"
#include <algorithm>
#include <engine/physics/collider.h>
#include <engine/scene/components.h>
#include <utility>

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

// Large pieces of ground are the same, so it says how many tiles of each kind follow each other.
static void putGround(Message& message, const entt::registry& registry, entt::entity entity) {
    const PaintedGround* ground = registry.try_get<PaintedGround>(entity);
    message.put(ground != nullptr);
    if (!ground) return;
    for (size_t start = 0, end = 0; start < ground->tiles.size(); start = end) {
        while (end < ground->tiles.size() && ground->tiles[end] == ground->tiles[start]) ++end;
        message.put(ground->tiles[start]);
        message.put(int(end - start));
    }
}

static void getGround(Message& message, entt::registry& registry, entt::entity entity) {
    if (!message.get<bool>()) return;
    PaintedGround ground;
    for (size_t place = 0; place < ground.tiles.size() && !message.broken();) {
        const GroundId id = message.get<GroundId>();
        const size_t end = place + size_t(std::clamp(message.get<int>(), 1, int(ground.tiles.size() - place)));
        std::fill(ground.tiles.begin() + place, ground.tiles.begin() + end, int(id) < groundTypeCount() ? id : GroundId(0));
        place = end;
    }
    registry.emplace_or_replace<PaintedGround>(entity, std::move(ground));
}

static void putEntity(Message& message, const entt::registry& registry, entt::entity entity) {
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
    putPart<Glass>(message, registry, entity);
    putPart<Strength>(message, registry, entity);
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
    putGround(message, registry, entity);
    putPart<RoadLine>(message, registry, entity);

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

void WorldWriter::update(const entt::registry& registry) {
    for (entt::entity entity : registry.view<entt::entity>()) {
        Message message(MessageKind::World);
        putEntity(message, registry, entity);
        Entry& entry = entries[entity];
        if (entry.bytes == message.data()) continue;
        entry.bytes = message.data();
        entry.version = ++newest;
    }
    std::erase_if(entries, [&](const auto& pair) { return !registry.valid(pair.first); });
}

void WorldWriter::write(Message& message, const entt::registry& registry, entt::entity player, const std::set<Square>& squares, Known& known) const {
    Known now;
    auto put = [&](auto& self, entt::entity entity) -> void { // also everything in it
        const Entry& entry = entries.at(entity);
        now[entity] = entry.version;
        if (const auto old = known.find(entity); old == known.end() || old->second != entry.version) {
            message.put(true); // here comes another one
            message.put(entity);
            message.putBytes(entry.bytes, sizeof(MessageKind));
        }
        if (const Container* container = registry.try_get<Container>(entity))
            for (entt::entity item : container->items) self(self, item);
        if (const Belongings* belongings = registry.try_get<Belongings>(entity))
            for (entt::entity item : belongings->items) self(self, item);
        if (const Carrier* carrier = registry.try_get<Carrier>(entity))
            for (entt::entity item : carrier->containers) self(self, item);
    };
    for (auto [entity, transform] : registry.view<const Transform>().each())
        if (entity == player || squares.contains(squareAt(transform.position))) put(put, entity);
    message.put(false);

    std::vector<entt::entity> gone; // or too far away now
    for (const auto& [entity, version] : known)
        if (!now.contains(entity)) gone.push_back(entity);
    putList(message, gone);
    known = std::move(now);
}

// A strange host must not make us read outside of the list.
static BuildingId checked(BuildingId id) { return int(id) >= 0 && int(id) < buildingTypeCount() ? id : BuildingId(0); }

void WorldCopy::read(Message& message) {
    auto getList = [&] {
        std::vector<entt::entity> list; // they can come before the entity itself, so make those already
        for (int left = message.get<int>(); left > 0 && !message.broken(); --left) list.push_back(findOrMake(message.get<entt::entity>()));
        return list;
    };

    while (message.get<bool>()) {
        entt::entity entity = findOrMake(message.get<entt::entity>());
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
        getPart<Glass>(message, registry, entity);
        getPart<Strength>(message, registry, entity);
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
        getGround(message, registry, entity);
        getPart<RoadLine>(message, registry, entity);
        if (RoadLine* line = registry.try_get<RoadLine>(entity)) line->length = line->length > 0 ? std::min(line->length, squareSize) : 0; // also when it is not a number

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

    // What is gone, or too far away now.
    for (int left = message.get<int>(); left > 0 && !message.broken(); --left)
        if (const auto found = ours.find(message.get<entt::entity>()); found != ours.end()) {
            registry.destroy(found->second);
            ours.erase(found);
        }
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
