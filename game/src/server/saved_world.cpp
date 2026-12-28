#include "saved_world.h"
#include "falling_trees.h"
#include "map.h"
#include "zombies.h"
#include "shared/building.h"
#include "shared/components.h"
#include "shared/items.h"
#include "shared/lamps.h"
#include "shared/message.h"
#include "shared/placing.h"
#include "shared/plants.h"
#include "shared/storeys.h"
#include "shared/trees.h"
#include <algorithm>
#include <cmath>
#include <engine/json.h>
#include <engine/scene/components.h>
#include <exception>
#include <iterator>
#include <optional>
#include <stdexcept>

// Raise it when an older game could no longer understand the file, and keep reading the older ones.
static const int fileVersion = 2;

static const char* const propNames[] = {"windmill", "stump", "dark_bush"}; // in the order of Prop::Kind

// --- Writing

static Json number(double value) {
    Json json{Json::Number};
    json.number = value;
    return json;
}
static Json word(const std::string& text) {
    Json json{Json::Text};
    json.text = text;
    return json;
}
static Json yes(bool value) {
    Json json{Json::Bool};
    json.yes = value;
    return json;
}
static void add(Json& object, const std::string& name, Json value) {
    object.names.push_back(name);
    object.values.push_back(std::move(value));
}

static Json placeJson(glm::vec3 position, float angle) {
    Json list{Json::List};
    for (float value : {position.x, position.y, position.z, angle}) list.values.push_back(number(value));
    return list;
}
static Json placeJson(const Transform& transform) { return placeJson(transform.position, transform.angles.y); }

static Json lampJson(const Lamp& lamp) {
    Json json{Json::Object};
    add(json, "left", number(lamp.left));
    add(json, "on", yes(lamp.on));
    return json;
}

static Json itemJson(const SavedItem& item);
static Json itemsJson(const std::vector<SavedItem>& items) {
    Json list{Json::List};
    for (const SavedItem& item : items) list.values.push_back(itemJson(item));
    return list;
}
static Json itemJson(const SavedItem& item) {
    Json json{Json::Object};
    add(json, "type", word(item.id));
    if (item.count != 1) add(json, "count", number(item.count));
    if (!item.inside.empty()) add(json, "inside", itemsJson(item.inside));
    if (item.lamp) add(json, "lamp", lampJson(*item.lamp));
    if (item.clothing) {
        if (item.clothing->dirt > 0) add(json, "dirt", number(item.clothing->dirt));
        if (item.clothing->blood > 0) add(json, "blood", number(item.clothing->blood));
    }
    if (item.durability) {
        add(json, "durability", number(item.durability->left));
        if (item.durability->sharp > 0) add(json, "sharpness", number(item.durability->sharp));
        if (item.durability->repaired > 0) add(json, "repaired", number(item.durability->repaired));
        if (item.durability->head > 0) add(json, "head", number(item.durability->head));
    }
    return json;
}

static Json lookJson(const Appearance& look) {
    Json json{Json::Object};
    for (int i = 0; i < Appearance::count; ++i) add(json, traitNames[i], word(chosen(look, Appearance::Trait(i)).id));
    return json;
}

static Json playerJson(const std::string& id, const SavedPlayer& player) {
    Json json{Json::Object};
    add(json, "id", word(id));
    add(json, "number", number(player.number));
    add(json, "name", word(player.name));
    add(json, "place", placeJson(player.position, player.angle));
    add(json, "hands", itemsJson(player.hands));
    add(json, "worn", itemsJson(player.worn));
    Json skills{Json::Object}, known{Json::List}, needs{Json::Object};
    for (int i = 0; i < skillCount(); ++i) {
        Json skill{Json::Object};
        add(skill, "level", number(player.skills.list[i].level));
        add(skill, "experience", number(player.skills.list[i].experience));
        add(skills, typeOf(SkillId(i)).id, skill);
    }
    for (const std::string& work : player.known.ids) known.values.push_back(word(work));
    for (int i = 0; i < needCount(); ++i) add(needs, typeOf(NeedId(i)).id, number(player.condition.needs[i]));
    Json health{Json::Object}, wounds{Json::List}, covers{Json::Object};
    for (const Wound& wound : player.health.wounds) {
        Json one{Json::Object};
        add(one, "type", word(typeOf(wound.id).id));
        add(one, "part", word(typeOf(wound.part).id));
        add(one, "left", number(wound.left));
        add(one, "dirt", number(wound.dirt));
        add(one, "infection", number(wound.infection));
        add(one, "cared", yes(wound.cared));
        wounds.values.push_back(one);
    }
    for (int i = 0; i < partCount(); ++i) {
        const Health::Cover& cover = player.health.covers[i];
        if (cover.item < 0) continue;
        Json one{Json::Object};
        add(one, "type", word(typeOf(ItemId(cover.item)).id));
        add(one, "clean", number(cover.clean));
        add(covers, typeOf(PartId(i)).id, one);
    }
    add(health, "whole", number(player.health.whole));
    Json sicknesses{Json::Object};
    for (int i = 0; i < sicknessCount(); ++i)
        if (player.health.sicknesses[i] > 0) add(sicknesses, typeOf(SicknessId(i)).id, number(player.health.sicknesses[i]));
    add(health, "sicknesses", sicknesses);
    add(health, "lived", number(player.health.lived));
    add(health, "wounds", wounds);
    add(health, "bandages", covers);
    add(json, "health", health);
    add(json, "look", lookJson(player.look));
    if (player.profession.id) add(json, "profession", word(typeOf(*player.profession.id).id));
    add(json, "skills", skills);
    add(json, "known", known);
    add(json, "needs", needs);
    return json;
}

std::string writeWorldFile(const entt::registry& registry, double days, const People& people) {
    Json props{Json::List}, trees{Json::List}, plants{Json::List}, buildings{Json::List}, blueprints{Json::List}, zombies{Json::List}, bodies{Json::List}, items{Json::List}, players{Json::List};
    for (auto [entity, prop, transform] : registry.view<const Prop, const Transform>().each()) {
        Json json{Json::Object};
        add(json, "type", word(propNames[prop.kind]));
        add(json, "place", placeJson(transform));
        props.values.push_back(json);
    }
    for (auto [entity, tree, transform] : registry.view<const Tree, const Transform>().each()) {
        Json json{Json::Object};
        add(json, "type", word(typeOf(tree.id).id));
        add(json, "place", placeJson(transform));
        add(json, "hits", number(tree.hits));
        add(json, "direction", number(tree.direction));
        if (tree.falling) add(json, "falling", yes(true));
        trees.values.push_back(json);
    }
    for (auto [entity, plant, transform] : registry.view<const Plant, const Transform>().each()) {
        Json json{Json::Object};
        add(json, "type", word(typeOf(plant.id).id));
        add(json, "place", placeJson(transform));
        add(json, "left", number(std::max(plant.left, 0.0f)));
        plants.values.push_back(json);
    }
    for (auto [entity, building, transform] : registry.view<const Building, const Transform>().each()) {
        Json json{Json::Object};
        add(json, "type", word(typeOf(building.id).id));
        add(json, "place", placeJson(transform));
        if (const Container* container = registry.try_get<Container>(entity)) {
            std::vector<SavedItem> inside;
            for (entt::entity item : container->items) inside.push_back(saveItem(registry, item));
            add(json, "inside", itemsJson(inside));
        }
        if (const Lamp* lamp = registry.try_get<Lamp>(entity)) add(json, "lamp", lampJson(*lamp));
        if (const Door* door = registry.try_get<Door>(entity); door && door->open) add(json, "open", yes(true));
        buildings.values.push_back(json);
    }
    for (auto [entity, blueprint, transform] : registry.view<const Blueprint, const Transform>().each()) {
        const std::vector<Work::Part>& materials = typeOf(blueprint.id).materials;
        Json json{Json::Object}, delivered{Json::Object};
        for (size_t i = 0; i < materials.size(); ++i) add(delivered, typeOf(materials[i].item).id, number(blueprint.delivered[i]));
        add(json, "type", word(typeOf(blueprint.id).id));
        add(json, "place", placeJson(transform));
        add(json, "builder", number(blueprint.builder));
        add(json, "delivered", delivered);
        blueprints.values.push_back(json);
    }
    for (auto [entity, zombie, transform] : registry.view<const Zombie, const Transform>(entt::exclude<Corpse>).each()) {
        Json json{Json::Object};
        add(json, "type", word(typeOf(zombie.id).id));
        add(json, "place", placeJson(transform));
        add(json, "health", number(zombie.health));
        std::vector<SavedItem> has;
        for (entt::entity item : registry.get<Belongings>(entity).items) has.push_back(saveItem(registry, item));
        add(json, "inside", itemsJson(has));
        add(json, "look", lookJson(registry.get<Appearance>(entity)));
        zombies.values.push_back(json);
    }
    for (auto [entity, container, transform] : registry.view<const Corpse, const Container, const Transform>().each()) {
        Json json{Json::Object};
        std::vector<SavedItem> inside;
        for (entt::entity item : container.items) inside.push_back(saveItem(registry, item));
        add(json, "name", word(container.name));
        add(json, "place", placeJson(transform));
        add(json, "inside", itemsJson(inside));
        add(json, "look", lookJson(registry.get<Appearance>(entity)));
        if (const Zombie* zombie = registry.try_get<Zombie>(entity)) add(json, "type", word(typeOf(zombie->id).id));
        if (const Rising* rising = registry.try_get<Rising>(entity)) {
            add(json, "turnsInto", word(typeOf(rising->id).id));
            add(json, "left", number(std::max(rising->left, 0.0f)));
        }
        bodies.values.push_back(json);
    }
    for (auto [entity, item, transform] : registry.view<const Item, const Transform>().each()) {
        Json json = itemJson(saveItem(registry, entity));
        add(json, "place", placeJson(transform));
        items.values.push_back(json);
    }
    for (const auto& [id, player] : people) players.values.push_back(playerJson(id, player));

    Json world{Json::Object};
    add(world, "version", number(fileVersion));
    add(world, "storeyHeight", number(storeyHeight));
    add(world, "days", number(days));
    add(world, "props", props);
    add(world, "trees", trees);
    add(world, "plants", plants);
    add(world, "buildings", buildings);
    add(world, "blueprints", blueprints);
    add(world, "zombies", zombies);
    add(world, "bodies", bodies);
    add(world, "items", items);
    add(world, "players", players);
    return writeJson(world);
}

// --- Reading. What is missing or of another kind gets a usual value, because it can come from an older game.

static double numberIn(const Json& json, const std::string& name, double usual = 0) {
    const Json* found = json.find(name);
    return found && found->kind == Json::Number && std::isfinite(found->number) ? found->number : usual;
}
static float between(const Json& json, const std::string& name, float least, float most) { return float(std::clamp(numberIn(json, name), double(least), double(most))); }
static std::string wordIn(const Json& json, const std::string& name) {
    const Json* found = json.find(name);
    return found && found->kind == Json::Text ? found->text : "";
}
static bool yesIn(const Json& json, const std::string& name) {
    const Json* found = json.find(name);
    return found && found->kind == Json::Bool && found->yes;
}
static const std::vector<Json>& listIn(const Json& json, const std::string& name) {
    static const std::vector<Json> nothing;
    const Json* found = json.find(name);
    return found && found->kind == Json::List ? found->values : nothing;
}

static Transform placeIn(const Json& json) {
    float values[4] = {};
    const std::vector<Json>& list = listIn(json, "place");
    for (size_t i = 0; i < 4 && i < list.size(); ++i)
        if (list[i].kind == Json::Number && std::isfinite(list[i].number)) values[i] = float(list[i].number);
    const float edge = mapSize / 2;
    return {{std::clamp(values[0], -edge, edge), std::clamp(values[1], 0.0f, 50.0f), std::clamp(values[2], -edge, edge)}, {0, values[3], 0}};
}

// The type of an entry, or nothing if the data files no longer have it. Find is such as findItem, which throws then.
template <typename Id>
static std::optional<Id> typeIn(const Json& json, Id (*find)(const std::string&)) {
    try {
        return find(wordIn(json, "type"));
    } catch (const std::exception&) {
        return {};
    }
}

static Appearance lookIn(const Json& json) {
    Appearance look;
    if (const Json* found = json.find("look"))
        for (int trait = 0; trait < Appearance::count; ++trait) {
            const std::vector<AppearanceChoice>& choices = choicesOf(Appearance::Trait(trait));
            for (int i = 0; i < int(choices.size()); ++i)
                if (choices[i].id == wordIn(*found, traitNames[trait])) look.choice[trait] = i;
        }
    return look;
}

static std::optional<Lamp> lampIn(const Json& json) {
    const Json* lamp = json.find("lamp");
    if (!lamp) return {};
    return Lamp{between(*lamp, "left", 0, 1e6f), yesIn(*lamp, "on")};
}

static std::vector<SavedItem> itemsIn(const Json& json, const std::string& name);
static std::optional<SavedItem> readItem(const Json& json) {
    if (!typeIn(json, findItem)) return {};
    SavedItem item{wordIn(json, "type"), int(std::clamp(numberIn(json, "count", 1), 1.0, 1e6)), itemsIn(json, "inside"), lampIn(json)};
    if (json.find("durability")) item.durability = Durability{int(between(json, "durability", 1, 1e6f)), int(between(json, "sharpness", 0, 1e6f)), int(between(json, "repaired", 0, 1000)), int(between(json, "head", 0, 1e6f))};
    if (json.find("dirt") || json.find("blood")) item.clothing = Clothing{between(json, "dirt", 0, 1), between(json, "blood", 0, 1)};
    return item;
}
static std::vector<SavedItem> itemsIn(const Json& json, const std::string& name) {
    std::vector<SavedItem> items;
    for (const Json& entry : listIn(json, name))
        if (std::optional<SavedItem> item = readItem(entry)) items.push_back(*item);
    return items;
}

static Health readHealth(const Json& json) {
    Health health;
    health.whole = between(json, "whole", 0, mostHealth);
    if (const Json* sicknesses = json.find("sicknesses"))
        for (int i = 0; i < sicknessCount(); ++i) health.sicknesses[i] = between(*sicknesses, typeOf(SicknessId(i)).id, 0, 1);
    health.lived = between(json, "lived", 0, 1e9f);
    for (const Json& one : listIn(json, "wounds")) {
        const std::optional<WoundId> id = typeIn(one, findWound);
        for (int i = 0; id && i < partCount(); ++i)
            if (typeOf(PartId(i)).id == wordIn(one, "part"))
                health.wounds.push_back({*id, PartId(i), between(one, "left", 0, 1), between(one, "dirt", 0, 1), between(one, "infection", 0, 1), yesIn(one, "cared")});
    }
    if (const Json* covers = json.find("bandages"))
        for (int i = 0; i < partCount(); ++i)
            if (const Json* one = covers->find(typeOf(PartId(i)).id))
                if (const std::optional<ItemId> item = typeIn(*one, findItem)) health.covers[i] = {int(*item), between(*one, "clean", 0, 1e6f)};
    return health;
}

static SavedPlayer readPlayer(const Json& json) {
    SavedPlayer player;
    player.number = int(between(json, "number", 0, 1e6f));
    player.name = wordIn(json, "name");
    if (player.name.empty()) player.name = newPlayer(player.number).name;
    const Transform place = placeIn(json);
    player.position = place.position;
    player.angle = place.angles.y;
    player.hands = itemsIn(json, "hands");
    player.worn = itemsIn(json, "worn");
    player.look = lookIn(json);
    // Without one, such as from an older game, he chooses when he joins.
    for (int i = 0; i < professionCount(); ++i)
        if (typeOf(ProfessionId(i)).id == wordIn(json, "profession")) player.profession.id = ProfessionId(i);
    if (const Json* skills = json.find("skills"))
        for (int i = 0; i < skillCount(); ++i)
            if (const Json* skill = skills->find(typeOf(SkillId(i)).id))
                player.skills.list[i] = {int(between(*skill, "level", 0, float(maxLevel))), between(*skill, "experience", 0, 1e9f)};
    for (const Json& work : listIn(json, "known"))
        if (work.kind == Json::Text && canBeLearned(work.text)) player.known.ids.insert(work.text);
    if (const Json* needs = json.find("needs"))
        for (int i = 0; i < needCount(); ++i) player.condition.needs[i] = between(*needs, typeOf(NeedId(i)).id, 0, mostNeed);
    if (const Json* health = json.find("health")) player.health = readHealth(*health);
    return player;
}

// For a world from when floors were closer together, or further apart: brings each upper floor to its new height, with all that is on it.
static void moveStoreys(entt::registry& registry, People& people, float oldHeight) {
    auto move = [&](glm::vec3& position) {
        const float storey = glm::floor((position.y + 0.1f) / oldHeight); // a bit more, for what lies on top of a wall
        position.y = glm::max(position.y + storey * (storeyHeight - oldHeight), 0.0f);
    };
    for (auto [entity, transform] : registry.view<Transform>().each()) move(transform.position);
    for (auto& [id, player] : people) move(player.position);

    // Stairs changed below what is on them. Lift that a bit too high, and then let it fall.
    auto lift = [&](glm::vec3& position) {
        if (const float ground = groundUnder(registry, position).height; ground > position.y) position.y = ground + 0.3f;
    };
    for (auto [entity, item, transform] : registry.view<const Item, Transform>().each()) lift(transform.position);
    for (auto [entity, transform] : registry.view<const Corpse, Transform>().each()) lift(transform.position);
    for (auto& [id, player] : people) lift(player.position);
    letItemsFall(registry);
}

void readWorldFile(const std::string& text, entt::registry& registry, double& days, People& people) {
    const Json world = parseJson(text);
    const double version = numberIn(world, "version");
    if (version < 1) throw std::runtime_error("it is not a saved world");
    if (version > fileVersion) throw std::runtime_error("it was saved by a newer version of the game");
    days = std::clamp(numberIn(world, "days", days), 0.0, 1e6);

    for (const Json& json : listIn(world, "props")) {
        const auto name = std::find(std::begin(propNames), std::end(propNames), wordIn(json, "type"));
        const Transform place = placeIn(json);
        if (name != std::end(propNames)) addProp(registry, Prop::Kind(name - std::begin(propNames)), place.position, place.angles.y);
    }
    for (const Json& json : listIn(world, "trees")) {
        const std::optional<TreeId> id = typeIn(json, findTree);
        if (!id) continue;
        const Transform place = placeIn(json);
        const entt::entity entity = addTree(registry, *id, place.position, place.angles.y);
        Tree& tree = registry.get<Tree>(entity);
        tree.hits = int(between(json, "hits", 0, 1e6f));
        tree.direction = float(numberIn(json, "direction"));
        if (yesIn(json, "falling")) letFall(registry, entity);
    }
    for (const Json& json : listIn(world, "plants"))
        if (const std::optional<PlantId> id = typeIn(json, findPlant)) {
            const Transform place = placeIn(json);
            registry.get<Plant>(addPlant(registry, *id, place.position, place.angles.y)).left = between(json, "left", 0, 1e6f);
        }
    for (const Json& json : listIn(world, "buildings")) {
        const std::optional<BuildingId> id = typeIn(json, findBuilding);
        const Transform place = placeIn(json);
        const entt::entity building = id ? addBuilding(registry, *id, place.position, place.angles.y) : entt::entity(entt::null);
        if (id && registry.all_of<Lamp>(building) && typeOf(*id).light->minutes > 0)
            if (const std::optional<Lamp> lamp = lampIn(json)) registry.replace<Lamp>(building, *lamp);
        if (id && registry.all_of<Door>(building)) setDoor(registry, building, yesIn(json, "open"));
        for (const SavedItem& saved : itemsIn(json, "inside")) {
            const entt::entity item = restoreItem(registry, saved);
            if (id && registry.all_of<Container>(building)) registry.get<Container>(building).items.push_back(item);
            else putOnGround(registry, item, place.position); // it can no longer hold things
        }
    }
    for (const Json& json : listIn(world, "blueprints")) {
        const std::optional<BuildingId> id = typeIn(json, findBuilding);
        if (!id) continue;
        const entt::entity entity = addBlueprint(registry, *id, placeIn(json), int(between(json, "builder", 0, 1e6f)));
        const std::vector<Work::Part>& materials = typeOf(*id).materials;
        if (const Json* delivered = json.find("delivered"))
            for (size_t i = 0; i < materials.size(); ++i)
                registry.get<Blueprint>(entity).delivered[i] = int(between(*delivered, typeOf(materials[i].item).id, 0, float(materials[i].count)));
    }
    for (const Json& json : listIn(world, "zombies"))
        if (const std::optional<ZombieId> id = typeIn(json, findZombie)) {
            std::vector<entt::entity> has;
            for (const SavedItem& saved : itemsIn(json, "inside")) has.push_back(restoreItem(registry, saved));
            const bool isOld = !json.find("inside"); // from when zombies got their clothes only when they died
            const entt::entity zombie = isOld ? addZombie(registry, *id, placeIn(json)) : addZombie(registry, *id, placeIn(json), lookIn(json), has);
            if (json.find("health")) registry.get<Zombie>(zombie).health = between(json, "health", 1, typeOf(*id).health);
        }
    for (const Json& json : listIn(world, "bodies")) {
        std::vector<entt::entity> inside;
        for (const SavedItem& saved : itemsIn(json, "inside")) inside.push_back(restoreItem(registry, saved));
        if (const std::optional<ZombieId> id = typeIn(json, findZombie)) {
            addDeadZombie(registry, *id, placeIn(json), lookIn(json), inside);
            continue;
        }
        const entt::entity body = addCorpse(registry, placeIn(json), wordIn(json, "name"), lookIn(json), inside);
        for (int i = 0; i < zombieTypeCount(); ++i)
            if (typeOf(ZombieId(i)).id == wordIn(json, "turnsInto")) registry.emplace<Rising>(body, ZombieId(i), between(json, "left", 0, 1000));
    }
    for (const Json& json : listIn(world, "items"))
        if (const std::optional<SavedItem> saved = readItem(json)) {
            const Transform place = placeIn(json);
            putOnGround(registry, restoreItem(registry, *saved), place.position, place.angles.y);
        }
    for (const Json& json : listIn(world, "players"))
        if (const std::string id = wordIn(json, "id"); isPlayerId(id)) people[id] = readPlayer(json);

    const float oldHeight = float(std::clamp(numberIn(world, "storeyHeight", 2.4), 1.0, 10.0)); // 2.4 is from before it was saved
    if (oldHeight != storeyHeight) moveStoreys(registry, people, oldHeight);
}
