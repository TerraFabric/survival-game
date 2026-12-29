#include "saved_world.h"
#include "falling_trees.h"
#include "map.h"
#include "zombies.h"
#include "shared/building.h"
#include "shared/components.h"
#include "shared/day.h"
#include "shared/ground.h"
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
#include <sstream>
#include <stdexcept>

// Raise it when an older game could no longer understand the file, and keep reading the older ones.
static const int fileVersion = 3;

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

// Such as "grass 500 dirt 12": how many tiles of each kind follow each other. Empty if it is all of the usual kind.
static std::string groundText(const PaintedGround& ground) {
    std::string text;
    if (std::all_of(ground.tiles.begin(), ground.tiles.end(), [](GroundId id) { return id == GroundId(0); })) return text;
    for (size_t start = 0, end = 0; start < ground.tiles.size(); start = end) {
        while (end < ground.tiles.size() && ground.tiles[end] == ground.tiles[start]) ++end;
        text += (text.empty() ? "" : " ") + typeOf(ground.tiles[start]).id + " " + std::to_string(end - start);
    }
    return text;
}

// The things of one square, by kind.
struct SquareLists {
    Json props{Json::List}, trees{Json::List}, plants{Json::List}, buildings{Json::List}, blueprints{Json::List}, zombies{Json::List}, bodies{Json::List}, items{Json::List}, lines{Json::List};
    std::string ground;
};

SquareTexts writeSquares(const entt::registry& registry, const std::set<Square>& squares, double days) {
    std::map<Square, SquareLists> lists;
    for (Square square : squares) lists[square];
    auto listsAt = [&](const Transform& transform) { // null for another square
        const auto found = lists.find(squareAt(transform.position));
        return found == lists.end() ? nullptr : &found->second;
    };
    for (auto [entity, prop, transform] : registry.view<const Prop, const Transform>().each()) {
        SquareLists* there = listsAt(transform);
        if (!there) continue;
        Json json{Json::Object};
        add(json, "type", word(propNames[prop.kind]));
        add(json, "place", placeJson(transform));
        there->props.values.push_back(json);
    }
    for (auto [entity, tree, transform] : registry.view<const Tree, const Transform>().each()) {
        SquareLists* there = listsAt(transform);
        if (!there) continue;
        Json json{Json::Object};
        add(json, "type", word(typeOf(tree.id).id));
        add(json, "place", placeJson(transform));
        add(json, "hits", number(tree.hits));
        add(json, "direction", number(tree.direction));
        if (tree.falling) add(json, "falling", yes(true));
        there->trees.values.push_back(json);
    }
    for (auto [entity, plant, transform] : registry.view<const Plant, const Transform>().each()) {
        SquareLists* there = listsAt(transform);
        if (!there) continue;
        Json json{Json::Object};
        add(json, "type", word(typeOf(plant.id).id));
        add(json, "place", placeJson(transform));
        add(json, "left", number(std::max(plant.left, 0.0f)));
        there->plants.values.push_back(json);
    }
    for (auto [entity, building, transform] : registry.view<const Building, const Transform>().each()) {
        SquareLists* there = listsAt(transform);
        if (!there) continue;
        Json json{Json::Object};
        add(json, "type", word(typeOf(building.id).id));
        add(json, "place", placeJson(transform));
        if (const Container* container = registry.try_get<Container>(entity)) {
            std::vector<SavedItem> inside;
            for (entt::entity item : container->items) inside.push_back(saveItem(registry, item));
            add(json, "inside", itemsJson(inside));
        }
        if (const Lamp* lamp = registry.try_get<Lamp>(entity); lamp && typeOf(building.id).light->minutes > 0) add(json, "lamp", lampJson(*lamp));
        if (const Glass* glass = registry.try_get<Glass>(entity); glass && glass->broken) add(json, "broken", yes(true));
        if (isOpen(registry, entity)) add(json, "open", yes(true));
        if (const Strength* strength = registry.try_get<Strength>(entity); strength && strength->left > 0 && strength->left < typeOf(building.id).strength) add(json, "strength", number(strength->left));
        there->buildings.values.push_back(json);
    }
    for (auto [entity, blueprint, transform] : registry.view<const Blueprint, const Transform>().each()) {
        SquareLists* there = listsAt(transform);
        if (!there) continue;
        const std::vector<Work::Part>& materials = typeOf(blueprint.id).materials;
        Json json{Json::Object}, delivered{Json::Object};
        for (size_t i = 0; i < materials.size(); ++i) add(delivered, typeOf(materials[i].item).id, number(blueprint.delivered[i]));
        add(json, "type", word(typeOf(blueprint.id).id));
        add(json, "place", placeJson(transform));
        add(json, "builder", number(blueprint.builder));
        add(json, "delivered", delivered);
        there->blueprints.values.push_back(json);
    }
    for (auto [entity, zombie, transform] : registry.view<const Zombie, const Transform>(entt::exclude<Corpse>).each()) {
        SquareLists* there = listsAt(transform);
        if (!there) continue;
        Json json{Json::Object};
        add(json, "type", word(typeOf(zombie.id).id));
        add(json, "place", placeJson(transform));
        add(json, "health", number(zombie.health));
        std::vector<SavedItem> has;
        for (entt::entity item : registry.get<Belongings>(entity).items) has.push_back(saveItem(registry, item));
        add(json, "inside", itemsJson(has));
        add(json, "look", lookJson(registry.get<Appearance>(entity)));
        there->zombies.values.push_back(json);
    }
    for (auto [entity, container, transform] : registry.view<const Corpse, const Container, const Transform>().each()) {
        SquareLists* there = listsAt(transform);
        if (!there) continue;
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
        there->bodies.values.push_back(json);
    }
    for (auto [entity, item, transform] : registry.view<const Item, const Transform>().each()) {
        SquareLists* there = listsAt(transform);
        if (!there) continue;
        Json json = itemJson(saveItem(registry, entity));
        add(json, "place", placeJson(transform));
        there->items.values.push_back(json);
    }
    for (auto [entity, ground, transform] : registry.view<const PaintedGround, const Transform>().each())
        if (SquareLists* there = listsAt(transform)) there->ground = groundText(ground);
    for (auto [entity, line, transform] : registry.view<const RoadLine, const Transform>().each())
        if (SquareLists* there = listsAt(transform)) {
            Json json{Json::Object};
            add(json, "place", placeJson(transform));
            add(json, "length", number(line.length));
            there->lines.values.push_back(json);
        }

    SquareTexts texts;
    for (auto& [square, there] : lists) {
        Json json{Json::Object};
        add(json, "version", number(fileVersion));
        add(json, "storeyHeight", number(storeyHeight));
        if (days > 0) add(json, "days", number(days)); // not for the map, where time stands still
        const size_t nothing = json.names.size();
        for (auto [name, list] : {std::pair("props", &there.props), std::pair("trees", &there.trees), std::pair("plants", &there.plants), std::pair("buildings", &there.buildings),
                                  std::pair("blueprints", &there.blueprints), std::pair("zombies", &there.zombies), std::pair("bodies", &there.bodies), std::pair("items", &there.items), std::pair("roadLines", &there.lines)})
            if (!list->values.empty()) add(json, name, std::move(*list));
        if (!there.ground.empty()) add(json, "ground", word(there.ground));
        texts[square] = json.names.size() == nothing ? "" : writeJson(json);
    }
    return texts;
}

std::string writeWorldFile(const SavedWorld& world) {
    Json squares{Json::List}, players{Json::List};
    for (const auto& [square, text] : world.squares) {
        Json json{Json::Object};
        add(json, "x", number(square.x));
        add(json, "z", number(square.z));
        add(json, "text", word(text)); // as it is, so opening and saving a large world is quick
        squares.values.push_back(json);
    }
    for (const auto& [id, player] : world.people) players.values.push_back(playerJson(id, player));
    Json json{Json::Object};
    add(json, "version", number(fileVersion));
    add(json, "storeyHeight", number(storeyHeight));
    add(json, "days", number(world.days));
    add(json, "squares", squares);
    add(json, "players", players);
    return writeJson(json);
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

// How high the storeys were when it was written. 2.4 is from before it was saved.
static float storeyHeightIn(const Json& json) { return float(std::clamp(numberIn(json, "storeyHeight", 2.4), 1.0, 10.0)); }

// The new height of a place, for a world from when floors were closer together, or further apart.
static float movedHeight(float height, float oldHeight) {
    const float storey = glm::floor((height + 0.1f) / oldHeight); // a bit more, for what lies on top of a wall
    return glm::max(height + storey * (storeyHeight - oldHeight), 0.0f);
}

// Brings each upper floor to its new height, with all that is on it.
static void moveStoreys(entt::registry& registry, float oldHeight) {
    for (auto [entity, transform] : registry.view<Transform>().each()) transform.position.y = movedHeight(transform.position.y, oldHeight);

    // Stairs changed below what is on them. Lift that a bit too high, and then let it fall.
    auto lift = [&](glm::vec3& position) {
        if (const float ground = groundUnder(registry, position).height; ground > position.y) position.y = ground + 0.3f;
    };
    for (auto [entity, item, transform] : registry.view<const Item, Transform>().each()) lift(transform.position);
    for (auto [entity, transform] : registry.view<const Corpse, Transform>().each()) lift(transform.position);
    letItemsFall(registry);
}

static void checkVersion(const Json& json) {
    const double version = numberIn(json, "version");
    if (version < 1) throw std::runtime_error("it is not a saved world");
    if (version > fileVersion) throw std::runtime_error("it was saved by a newer version of the game");
}

static PaintedGround readGround(const std::string& text) {
    PaintedGround ground;
    std::istringstream words(text);
    std::string id;
    long long count = 0;
    for (size_t place = 0; place < ground.tiles.size() && words >> id >> count;) {
        const size_t end = place + size_t(std::clamp(count, 1ll, (long long)(ground.tiles.size() - place)));
        GroundId kind{0}; // for one that no longer exists
        for (int i = 0; i < groundTypeCount(); ++i)
            if (typeOf(GroundId(i)).id == id) kind = GroundId(i);
        std::fill(ground.tiles.begin() + place, ground.tiles.begin() + end, kind);
        place = end;
    }
    return ground;
}

// Everything but the players and the ground. Passed: the seconds since it was written.
static void readThings(const Json& world, entt::registry& registry, float passed) {
    // It burned on, but not all the way: the next tick puts it out, and knows what is left of it then.
    auto burnOn = [&](std::optional<Lamp> lamp) {
        if (lamp && lamp->on) lamp->left = std::max(lamp->left - passed, 0.01f);
        return lamp;
    };
    for (const Json& json : listIn(world, "props")) {
        const auto name = std::find(std::begin(propNames), std::end(propNames), wordIn(json, "type"));
        const Transform place = placeIn(json);
        if (name != std::end(propNames)) addProp(registry, Prop::Kind(name - std::begin(propNames)), place.position, place.angles.y);
    }
    for (const Json& json : listIn(world, "roadLines")) {
        const Transform place = placeIn(json);
        addRoadLine(registry, place.position, place.angles.y, between(json, "length", 0, squareSize));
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
            registry.get<Plant>(addPlant(registry, *id, place.position, place.angles.y)).left = std::max(between(json, "left", 0, 1e6f) - passed, 0.0f);
        }
    for (const Json& json : listIn(world, "buildings")) {
        const std::optional<BuildingId> id = typeIn(json, findBuilding);
        const Transform place = placeIn(json);
        const entt::entity building = id ? addBuilding(registry, *id, place.position, place.angles.y) : entt::entity(entt::null);
        if (id && registry.all_of<Lamp>(building) && typeOf(*id).light->minutes > 0)
            if (const std::optional<Lamp> lamp = burnOn(lampIn(json))) registry.replace<Lamp>(building, *lamp);
        if (id && registry.all_of<Glass>(building)) registry.get<Glass>(building).broken = yesIn(json, "broken");
        if (id && canOpen(registry, building)) setOpen(registry, building, yesIn(json, "open"));
        if (id && registry.all_of<Strength>(building) && json.find("strength")) registry.get<Strength>(building).left = int(between(json, "strength", 1, float(typeOf(*id).strength)));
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
            if (typeOf(ZombieId(i)).id == wordIn(json, "turnsInto")) registry.emplace<Rising>(body, ZombieId(i), between(json, "left", 0, 1000) - passed);
    }
    for (const Json& json : listIn(world, "items"))
        if (std::optional<SavedItem> saved = readItem(json)) {
            saved->lamp = burnOn(saved->lamp);
            const Transform place = placeIn(json);
            putOnGround(registry, restoreItem(registry, *saved), place.position, place.angles.y);
        }
}

void readSquare(entt::registry& registry, Square square, const std::string& text, double days) {
    if (text.empty()) return;
    const Json json = parseJson(text);
    checkVersion(json);
    if (const std::string ground = wordIn(json, "ground"); !ground.empty()) addGround(registry, square, readGround(ground));
    const float passed = float(std::clamp(days - numberIn(json, "days", days), 0.0, 1e4) * minutesPerDay * 60);
    const float oldHeight = storeyHeightIn(json);
    if (oldHeight == storeyHeight) return readThings(json, registry, passed);
    // Somewhere else first, because it moves everything that is there.
    entt::registry old;
    readThings(json, old, passed);
    moveStoreys(old, oldHeight);
    std::set<Square> squares;
    for (auto [entity, transform] : old.view<const Transform>().each()) squares.insert(squareAt(transform.position));
    for (const auto& [square, moved] : writeSquares(old, squares, days)) readThings(parseJson(moved), registry, 0);
}

void clearSquares(entt::registry& registry, const std::set<Square>& squares) {
    std::vector<entt::entity> gone;
    for (auto [entity, transform] : registry.view<const Transform>().each())
        if (registry.any_of<Building, Blueprint, Item, Tree, Plant, Prop, Zombie, Corpse, PaintedGround, RoadLine>(entity) && squares.contains(squareAt(transform.position))) gone.push_back(entity);
    for (entt::entity entity : gone) destroyWithContents(registry, entity);
}

SavedWorld readWorldFile(const std::string& text) {
    const Json json = parseJson(text);
    checkVersion(json);
    SavedWorld world;
    world.days = std::clamp(numberIn(json, "days", firstMorning), 0.0, 1e6);
    const float oldHeight = storeyHeightIn(json);
    for (const Json& one : listIn(json, "players"))
        if (const std::string id = wordIn(one, "id"); isPlayerId(id)) {
            world.people[id] = readPlayer(one);
            if (oldHeight != storeyHeight) world.people[id].position.y = movedHeight(world.people[id].position.y, oldHeight);
        }
    if (json.find("squares")) {
        for (const Json& one : listIn(json, "squares")) world.squares[{int(numberIn(one, "x")), int(numberIn(one, "z"))}] = wordIn(one, "text");
        return world;
    }
    // From before there were squares: the whole world was 64 units wide, so it is in the four around the middle.
    entt::registry all;
    readThings(json, all, 0);
    if (oldHeight != storeyHeight) moveStoreys(all, oldHeight);
    std::set<Square> squares{{-1, -1}, {0, -1}, {-1, 0}, {0, 0}};
    for (auto [entity, transform] : all.view<const Transform>().each()) squares.insert(squareAt(transform.position));
    world.squares = writeSquares(all, squares, world.days);
    return world;
}
