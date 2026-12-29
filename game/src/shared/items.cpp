#include "items.h"
#include "building.h"
#include "clothes.h"
#include "storeys.h"
#include "components.h"
#include "data_file.h"
#include "zombies.h"
#include <algorithm>
#include <cmath>
#include <engine/physics/collider.h>
#include <engine/scene/components.h>
#include <format>
#include <stdexcept>

const char* const sizeNames[4] = {"small", "medium", "large", "bulky"};
const std::vector<std::string> slotNames{"legs", "back", "torso", "feet", "head"}; // in the order of Slot

// --- The types

static std::vector<ItemType> types; // in the order of the file

void readHolds(Entry& entry, float& weight, Size& largest) {
    Entry holds = entry.inside("holds");
    weight = holds.number("weight");
    largest = Size(holds.choice("largest", {std::begin(sizeNames), std::end(sizeNames)}));
    holds.checkNames();
}

static Meal readMeal(Entry entry, Meal::Kind kind) {
    Meal meal{kind, entry.number("seconds"), readAmounts(entry, "lowers"), entry.has("leaves") ? entry.text("leaves") : ""};
    entry.checkNames();
    return meal;
}

static float readChance(Entry& entry, const std::string& name) {
    const float chance = entry.number(name);
    if (chance > 1) entry.fail("\"" + name + "\" can't be more than 1");
    return chance;
}

Sharpening readSharpening(Entry entry) {
    Sharpening how{entry.number("seconds"), readChance(entry, "slips")};
    entry.checkNames();
    return how;
}

static Mending readMending(Entry entry) {
    Mending mends{.gives = readChance(entry, "gives"), .fails = readChance(entry, "fails"), .level = entry.level("level"), .experience = entry.number("experience")};
    if (entry.has("count")) mends.count = entry.count("count");
    if (mends.level > maxLevel) entry.fail("the highest \"level\" is " + std::to_string(maxLevel));
    entry.checkNames();
    return mends;
}

static Weapon readWeapon(Entry entry) {
    Weapon weapon{Weapon::Way(entry.choice("way", {"swing", "chop", "strike", "stab"}))}; // in the order of Weapon::Way
    try {
        weapon.skill = findSkill(entry.text("skill"));
    } catch (const std::exception& error) {
        entry.fail(error.what());
    }
    weapon.damage = entry.number("damage");
    weapon.reach = entry.number("reach");
    weapon.seconds = entry.number("seconds");
    weapon.push = entry.number("push");
    entry.checkNames();
    return weapon;
}

static ItemType readType(Entry& entry) {
    const std::vector<std::string> sizes(std::begin(sizeNames), std::end(sizeNames));
    ItemType type;
    type.id = entry.id;
    type.name = entry.text("name");
    type.category = entry.text("category");
    type.weight = entry.number("weight");
    type.size = Size(entry.choice("size", sizes));
    if (entry.has("inHands")) type.inHands = entry.count("inHands");
    const float usual[] = {0.3f, 0.5f, 0.8f, 1.2f}; // for each size, if the entry has no "seconds" of its own
    type.seconds = entry.has("seconds") ? entry.number("seconds") : usual[int(type.size)];
    type.uses = entry.texts("uses");
    if (entry.has("slow")) type.slow = entry.number("slow");
    if (entry.has("durability")) type.durability = entry.count("durability");
    if (entry.has("sharpness")) type.sharpness = entry.count("sharpness");
    if (type.sharpness && !type.durability) entry.fail("something with \"sharpness\" also needs \"durability\"");
    if (type.sharpness > type.durability) entry.fail("\"sharpness\" can't be more than \"durability\"");
    if (entry.has("head")) type.head = entry.text("head");
    if (!type.head.empty() && !type.durability) entry.fail("something with a \"head\" also needs \"durability\", for its handle");
    if (!type.head.empty() && type.sharpness) entry.fail("the \"sharpness\" belongs to its \"head\"");
    type.repair = entry.texts("repair");
    if (!type.repair.empty() && !type.durability) entry.fail("something with \"repair\" also needs \"durability\"");
    if (entry.has("mends")) type.mends = readMending(entry.inside("mends"));
    if (entry.has("sharpens")) type.sharpens = readSharpening(entry.inside("sharpens"));
    if (entry.has("weapon")) type.weapon = readWeapon(entry.inside("weapon"));
    type.teaches = entry.texts("teaches");
    if (entry.has("eat")) type.meal = readMeal(entry.inside("eat"), Meal::Eat);
    if (entry.has("drink")) type.meal = readMeal(entry.inside("drink"), Meal::Drink);
    if (entry.has("read")) type.meal = readMeal(entry.inside("read"), Meal::Read);
    if (entry.has("treats")) type.treatment = readTreatment(entry.inside("treats"));
    if (entry.has("light")) type.light = readLamp(entry.inside("light"));
    if (entry.has("wear")) type.wear = Slot(entry.choice("wear", slotNames));
    if (entry.has("covers")) type.garment = readGarment(entry);
    if (type.garment && !type.wear) entry.fail("something with \"covers\" also needs \"wear\"");
    if (entry.has("holds")) readHolds(entry, type.holds, type.largestInside);

    type.sprite = entry.text("sprite");
    if (entry.has("grip")) type.grip = float(entry.get("grip", Json::Number).number);
    return type;
}

void loadItems() {
    types.clear();
    readDataFile("items.json", [](Entry& entry) { types.push_back(readType(entry)); });
    for (const ItemType& type : types)
        if (type.meal && !type.meal->leaves.empty()) findItem(type.meal->leaves); // throws if it doesn't exist
    for (const ItemType& type : types)
        if (type.treatment && !type.treatment->leaves.empty()) findItem(type.treatment->leaves);
    for (const ItemType& type : types)
        if (type.light) checkLamp(*type.light);
    for (const ItemType& type : types)
        for (const std::string& material : type.repair)
            if (!typeOf(findItem(material)).mends) throw std::runtime_error("items.json: \"" + type.id + "\" is repaired with \"" + material + "\", but that has no \"mends\"");
    for (ItemType& type : types) {
        if (type.head.empty()) continue;
        const ItemType& head = typeOf(findItem(type.head));
        if (!head.head.empty()) throw std::runtime_error("items.json: \"" + type.id + "\" has a \"head\" that has a head itself");
        type.sharpness = head.sharpness;
    }
}

int itemTypeCount() { return int(types.size()); }

const ItemType& typeOf(ItemId id) { return types[int(id)]; }

ItemId findItem(const std::string& id) {
    for (int i = 0; i < itemTypeCount(); ++i)
        if (types[i].id == id) return ItemId(i);
    throw std::runtime_error("There is no item \"" + id + "\" in items.json");
}

// --- Questions

static bool contains(const std::vector<entt::entity>& list, entt::entity entity) {
    return std::find(list.begin(), list.end(), entity) != list.end();
}

float weightInside(const entt::registry& registry, entt::entity container) {
    float weight = 0;
    for (entt::entity item : registry.get<Container>(container).items) weight += weightOf(registry, item);
    return weight;
}

float weightOf(const entt::registry& registry, entt::entity entity) {
    const Item& item = registry.get<Item>(entity);
    float weight = item.type().weight * item.count;
    if (registry.all_of<Container>(entity)) weight += weightInside(registry, entity);
    return weight;
}

float carriedWeight(const entt::registry& registry, entt::entity carrier) {
    float weight = 0;
    for (entt::entity container : registry.get<Carrier>(carrier).containers) // the hands are not an item
        weight += registry.all_of<Item>(container) ? weightOf(registry, container) : weightInside(registry, container);
    return weight;
}

float burden(const entt::registry& registry, entt::entity entity) {
    const Carrier& carrier = registry.get<Carrier>(entity);
    float extra = carriedWeight(registry, entity) - carrier.comfortable();
    return glm::clamp(extra / (carrier.most() - carrier.comfortable()), 0.0f, 1.0f);
}

bool isCarried(const entt::registry& registry, entt::entity carrier, entt::entity item) {
    const std::vector<entt::entity>& containers = registry.get<Carrier>(carrier).containers;
    if (contains(containers, item)) return true;
    for (entt::entity container : containers)
        if (contains(registry.get<Container>(container).items, item)) return true;
    return false;
}

// Lowers the count to what fits in the free room, and remembers why.
static void limit(Room& room, float free, float each, const std::string& problem) {
    int fits = std::max(0, int(std::floor((free + 0.001f) / each))); // a bit extra, because floats are not exact
    if (fits < room.count) room = {fits, problem};
}

static void limitByStrength(const entt::registry& registry, entt::entity carrier, entt::entity item, float each, Room& room, float takenOff = 0) {
    if (isCarried(registry, carrier, item)) return; // the total doesn't change
    limit(room, registry.get<Carrier>(carrier).most() - carriedWeight(registry, carrier) + takenOff, each, "Too heavy, you would strain yourself");
}

Room roomInside(const entt::registry& registry, entt::entity carrier, entt::entity entity, entt::entity to) {
    const Item& item = registry.get<Item>(entity);
    const Container& container = registry.get<Container>(to);
    if (entity == to) return {0, "It can't go inside itself"};
    if (contains(container.items, entity)) return {item.count}; // already there
    if (item.type().size > container.largest)
        return {0, std::format("{}: too big, it only takes up to {}", container.name, sizeNames[int(container.largest)])};

    Room room{item.count};
    float each = weightOf(registry, entity) / item.count;
    limit(room, container.maxWeight - weightInside(registry, to), each, container.name + ": no room for more weight");
    if (container.hands && item.type().size == Size::Bulky) {
        float free = registry.get<Carrier>(carrier).strength; // 1 is a pair of hands
        for (entt::entity held : container.items) {
            const Item& other = registry.get<Item>(held);
            if (other.type().size == Size::Bulky) free -= float(other.count) / other.type().inHands;
        }
        limit(room, free, 1.0f / item.type().inHands, "Your hands are full");
    }
    if (contains(registry.get<Carrier>(carrier).containers, to)) limitByStrength(registry, carrier, entity, each, room);
    return room;
}

std::vector<entt::entity> sameBeside(const entt::registry& registry, entt::entity item) {
    std::vector<entt::entity> same;
    if (!registry.get<Item>(item).type().stacks()) return same;
    for (auto [entity, container] : registry.view<const Container>().each()) {
        if (!contains(container.items, item)) continue;
        for (entt::entity other : container.items)
            if (other != item && registry.get<Item>(other).id == registry.get<Item>(item).id) same.push_back(other);
    }
    return same;
}

entt::entity wornOn(const entt::registry& registry, entt::entity carrier, Slot slot) {
    for (entt::entity worn : registry.get<Carrier>(carrier).containers) {
        const Wearable* wearable = registry.try_get<Wearable>(worn);
        if (wearable && wearable->slot == slot) return worn;
    }
    return entt::null;
}

Room roomToWear(const entt::registry& registry, entt::entity carrier, entt::entity entity) {
    if (contains(registry.get<Carrier>(carrier).containers, entity)) return {1};
    const Wearable* wearable = registry.try_get<Wearable>(entity);
    if (!wearable) return {0, "You can't wear that. Drop it on a container"};
    const entt::entity old = wornOn(registry, carrier, wearable->slot); // comes off, so its weight doesn't count
    Room room{1};
    limitByStrength(registry, carrier, entity, weightOf(registry, entity), room, old == entt::null ? 0 : weightOf(registry, old));
    return room;
}

// --- Actions

entt::entity addItem(entt::registry& registry, ItemId id, int count) {
    entt::entity item = registry.create();
    registry.emplace<Item>(item, id, count);
    const ItemType& type = typeOf(id);
    if (type.isContainer()) registry.emplace<Container>(item, type.name, type.holds, type.largestInside);
    if (type.wear) registry.emplace<Wearable>(item, *type.wear);
    if (type.garment) registry.emplace<Clothing>(item);
    if (type.light) registry.emplace<Lamp>(item, newLamp(*type.light));
    if (type.durability) registry.emplace<Durability>(item, type.durability, type.sharpness, 0, type.head.empty() ? 0 : typeOf(findItem(type.head)).durability);
    return item;
}

std::vector<entt::entity> addItems(entt::registry& registry, ItemId id, int count) {
    if (typeOf(id).stacks()) return {addItem(registry, id, count)};
    std::vector<entt::entity> items;
    for (int i = 0; i < count; ++i) items.push_back(addItem(registry, id, 1));
    return items;
}

// Removes an item from wherever it is: a container, someone's body or the ground.
static void takeAway(entt::registry& registry, entt::entity item) {
    for (auto [entity, container] : registry.view<Container>().each()) std::erase(container.items, item);
    for (auto [entity, carrier] : registry.view<Carrier>().each()) std::erase(carrier.containers, item);
    registry.remove<Transform>(item);
}

void destroyWithContents(entt::registry& registry, entt::entity entity) {
    std::vector<entt::entity> inside; // a copy, because the container goes too
    if (const Container* container = registry.try_get<Container>(entity)) inside = container->items;
    if (const Belongings* belongings = registry.try_get<Belongings>(entity)) inside.insert(inside.end(), belongings->items.begin(), belongings->items.end());
    registry.destroy(entity);
    for (entt::entity item : inside)
        if (registry.valid(item)) destroyWithContents(registry, item);
}

void removeSome(entt::registry& registry, entt::entity item, int count) {
    int left = registry.get<Item>(item).count -= count;
    if (left > 0) return;
    takeAway(registry, item);
    registry.destroy(item);
}

void putInside(entt::registry& registry, entt::entity carrier, entt::entity entity, entt::entity to) {
    if (contains(registry.get<Container>(to).items, entity)) return;
    int count = roomInside(registry, carrier, entity, to).count;
    if (count == 0) return;

    // Some things stay on their own. The rest joins a stack of the same type.
    ItemId id = registry.get<Item>(entity).id;
    if (typeOf(id).stacks())
        for (entt::entity other : registry.get<Container>(to).items)
            if (registry.get<Item>(other).id == id) {
                registry.get<Item>(other).count += count;
                registry.get<Item>(entity).count -= count;
                if (registry.get<Item>(entity).count == 0) removeSome(registry, entity, 0);
                return;
            }

    if (count < registry.get<Item>(entity).count) { // split the stack
        registry.get<Item>(entity).count -= count;
        entity = registry.create();
        registry.emplace<Item>(entity, id, count);
    }
    takeAway(registry, entity);
    registry.get<Container>(to).items.push_back(entity);
}

void splitStack(entt::registry& registry, entt::entity carrier, entt::entity item, int count) {
    if (count < 1 || count >= registry.get<Item>(item).count) return;
    registry.get<Item>(item).count -= count;
    const entt::entity part = addItem(registry, registry.get<Item>(item).id, count);
    for (auto [entity, container] : registry.view<Container>().each())
        if (auto place = std::find(container.items.begin(), container.items.end(), item); place != container.items.end()) {
            container.items.insert(place + 1, part); // not with putInside, because that would join them again
            return;
        }
    drop(registry, carrier, part); // it lies on the ground
}

void joinStacks(entt::registry& registry, entt::entity item) {
    for (entt::entity other : sameBeside(registry, item)) {
        const int count = registry.get<Item>(other).count;
        registry.get<Item>(item).count += count;
        removeSome(registry, other, count);
    }
}

void wear(entt::registry& registry, entt::entity carrier, entt::entity item) {
    if (contains(registry.get<Carrier>(carrier).containers, item) || roomToWear(registry, carrier, item).count == 0) return;
    const entt::entity old = wornOn(registry, carrier, registry.get<Wearable>(item).slot);
    takeAway(registry, item);
    if (old != entt::null) takeAway(registry, old);
    registry.get<Carrier>(carrier).containers.push_back(item);
    if (old != entt::null) store(registry, carrier, old);
}

std::string nameOf(const Item& item) {
    return item.count == 1 ? item.type().name : std::format("{} x{}", item.type().name, item.count);
}

float sharpnessOf(const entt::registry& registry, entt::entity item) {
    const Durability* durability = registry.try_get<Durability>(item);
    const int full = registry.get<Item>(item).type().sharpness;
    return durability && full > 0 ? glm::clamp(float(durability->sharp) / float(full), 0.0f, 1.0f) : 1;
}

std::vector<std::string> conditionTexts(const entt::registry& registry, entt::entity item) {
    const Durability* durability = registry.try_get<Durability>(item);
    const ItemType& type = registry.get<Item>(item).type();
    if (!durability || type.durability == 0) return {};
    auto percent = [](float part) { return int(std::ceil(100 * part)); }; // rounded up, so a tool that still works never shows 0
    const int headMost = type.head.empty() ? 0 : typeOf(findItem(type.head)).durability;
    std::vector<std::string> texts{std::format("{}: {}%", type.head.empty() ? "Condition" : "Handle", percent(float(durability->left) / float(type.durability)))};
    if (headMost > 0) texts.push_back(std::format("Head: {}%", percent(float(durability->head) / float(headMost))));
    if (type.sharpness > 0) texts.push_back(std::format("Sharpness: {}%", percent(sharpnessOf(registry, item))));
    if (durability->repaired > 0) texts.push_back(std::format("Repaired {} {}", durability->repaired, durability->repaired == 1 ? "time" : "times"));
    return texts;
}

float standingHeight(const entt::registry& registry, entt::entity thing) {
    const Building* building = registry.try_get<Building>(thing);
    const Blueprint* blueprint = registry.try_get<Blueprint>(thing);
    const bool overhead = (building || blueprint) && typeOf(building ? building->id : blueprint->id).overhead;
    return registry.get<Transform>(thing).position.y - (overhead ? storeyHeight : 0);
}

bool isInReach(const entt::registry& registry, entt::entity carrier, entt::entity thing) {
    const float upAndDown = 1.5f; // units. The next floor is further
    const Collider* shape = registry.try_get<Collider>(thing);
    const glm::vec3 feet = registry.get<Transform>(carrier).position;
    if (glm::abs(standingHeight(registry, thing) - feet.y) > upAndDown) return false;
    return distanceTo(feet, registry.get<Transform>(thing), shape ? *shape : Collider{}) < reach;
}

bool canOpen(const entt::registry& registry, entt::entity carrier, entt::entity container) {
    return contains(registry.get<Carrier>(carrier).containers, container)
           || (registry.all_of<Transform>(container) && isInReach(registry, carrier, container));
}

bool canReach(const entt::registry& registry, entt::entity carrier, entt::entity item) {
    if (canOpen(registry, carrier, item)) return true;
    for (auto [entity, container] : registry.view<const Container>().each())
        if (contains(container.items, item)) return canOpen(registry, carrier, entity);
    return false;
}

entt::entity lyingThing(const entt::registry& registry, entt::entity item) {
    if (registry.all_of<Transform>(item)) return item;
    for (auto [entity, container] : registry.view<const Container>().each())
        if (contains(container.items, item)) return lyingThing(registry, entity);
    return entt::null;
}

void putOnGround(entt::registry& registry, entt::entity item, glm::vec3 position, float angle) {
    takeAway(registry, item);
    registry.emplace<Transform>(item, position, glm::vec3(0, angle, 0));
}

void drop(entt::registry& registry, entt::entity carrier, entt::entity item) {
    // Each at another angle, so they don't all lie on one spot.
    float angle = float(entt::to_integral(item) % 100) * 2.4f;
    const glm::vec3 feet = registry.get<Transform>(carrier).position;
    glm::vec3 place = feet + 0.8f * glm::vec3(glm::sin(angle), 0, glm::cos(angle));
    float edge = mapSize / 2 - 0.5f;
    place = {std::clamp(place.x, -edge, edge), feet.y, std::clamp(place.z, -edge, edge)};
    if (groundUnder(registry, place).height < feet.y - 1) place = feet; // not down the stairs
    place.y = groundUnder(registry, place).height;
    putOnGround(registry, item, place, angle);
}

void store(entt::registry& registry, entt::entity carrier, entt::entity item) {
    std::vector<entt::entity> containers = registry.get<Carrier>(carrier).containers;
    for (size_t i = containers.size(); i-- > 0;) { // the hands are the first one, so they are tried last
        putInside(registry, carrier, item, containers[i]);
        // All of it can be inside now, or have joined another stack.
        if (!registry.valid(item) || contains(registry.get<Container>(containers[i]).items, item)) return;
    }
    drop(registry, carrier, item);
}
