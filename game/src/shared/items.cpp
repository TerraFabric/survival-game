#include "items.h"
#include <algorithm>
#include <cmath>
#include <engine/scene/components.h>
#include <format>

const char* const sizeNames[4] = {"small", "medium", "large", "bulky"};

// --- The types, with simple boxes as shapes for now

struct Box {
    glm::vec3 center, size, color;
};
static std::vector<Vertex> boxes(std::initializer_list<Box> list) {
    std::vector<Vertex> vertices;
    for (const Box& box : list) addBox(vertices, box.center, box.size, box.color);
    return vertices;
}

ItemTypes::ItemTypes()
    : log{"Log", "Material", Icon::Log, 14, Size::Bulky,
          Mesh(boxes({{{0, 0.15f, 0}, {1.5f, 0.30f, 0.20f}, {0.42f, 0.30f, 0.22f}},
                      {{0, 0.15f, 0}, {1.5f, 0.20f, 0.30f}, {0.42f, 0.30f, 0.22f}},
                      {{0, 0.15f, 0}, {1.52f, 0.18f, 0.18f}, {0.78f, 0.62f, 0.42f}}})), 1},
      plank{"Plank", "Material", Icon::Plank, 3, Size::Bulky, Mesh(boxes({{{0, 0.05f, 0}, {1.5f, 0.10f, 0.25f}, {0.72f, 0.55f, 0.36f}}})), 4},
      nails{"Nails", "Material", Icon::Nails, 0.01f, Size::Small, Mesh(boxes({{{0, 0.08f, 0}, {0.25f, 0.16f, 0.20f}, {0.55f, 0.58f, 0.64f}}}))},
      food{"Canned food", "Food", Icon::Food, 0.4f, Size::Medium,
           Mesh(boxes({{{0, 0.12f, 0}, {0.20f, 0.24f, 0.20f}, {0.75f, 0.30f, 0.24f}},
                       {{0, 0.25f, 0}, {0.20f, 0.03f, 0.20f}, {0.75f, 0.76f, 0.78f}}}))},
      hammer{"Hammer", "Tool", Icon::Hammer, 0.9f, Size::Medium,
             Mesh(boxes({{{0, 0.05f, 0}, {0.50f, 0.08f, 0.08f}, {0.60f, 0.42f, 0.26f}},
                         {{0.25f, 0.07f, 0}, {0.12f, 0.14f, 0.32f}, {0.50f, 0.52f, 0.56f}}}))},
      axe{"Axe", "Tool", Icon::Axe, 2, Size::Large,
          Mesh(boxes({{{0, 0.05f, 0}, {0.95f, 0.08f, 0.08f}, {0.60f, 0.42f, 0.26f}},
                      {{0.42f, 0.06f, 0.12f}, {0.20f, 0.08f, 0.34f}, {0.58f, 0.60f, 0.64f}}}))},
      jeans{"Jeans", "Clothing", Icon::Jeans, 0.6f, Size::Medium, Mesh(boxes({{{0, 0.06f, 0}, {0.45f, 0.12f, 0.35f}, {0.25f, 0.35f, 0.55f}}}))},
      backpack{"Backpack", "Bag", Icon::Backpack, 1, Size::Large,
               Mesh(boxes({{{0, 0.30f, 0}, {0.45f, 0.60f, 0.28f}, {0.36f, 0.42f, 0.28f}},
                           {{0, 0.20f, 0.17f}, {0.32f, 0.26f, 0.10f}, {0.30f, 0.35f, 0.24f}}}))} {}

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
    float weight = item.type->weight * item.count;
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

static bool isCarried(const entt::registry& registry, entt::entity carrier, entt::entity item) {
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

static void limitByStrength(const entt::registry& registry, entt::entity carrier, entt::entity item, float each, Room& room) {
    if (isCarried(registry, carrier, item)) return; // the total doesn't change
    limit(room, registry.get<Carrier>(carrier).most() - carriedWeight(registry, carrier), each, "Too heavy, you would strain yourself");
}

Room roomInside(const entt::registry& registry, entt::entity carrier, entt::entity entity, entt::entity to) {
    const Item& item = registry.get<Item>(entity);
    const Container& container = registry.get<Container>(to);
    if (entity == to) return {0, "It can't go inside itself"};
    if (contains(container.items, entity)) return {item.count}; // already there
    if (item.type->size > container.largest)
        return {0, std::format("{}: too big, it only takes up to {}", container.name, sizeNames[int(container.largest)])};

    Room room{item.count};
    float each = weightOf(registry, entity) / item.count;
    limit(room, container.maxWeight - weightInside(registry, to), each, container.name + ": no room for more weight");
    if (container.hands && item.type->size == Size::Bulky) {
        float free = registry.get<Carrier>(carrier).strength; // 1 is a pair of hands
        for (entt::entity held : container.items) {
            const Item& other = registry.get<Item>(held);
            if (other.type->size == Size::Bulky) free -= float(other.count) / other.type->inHands;
        }
        limit(room, free, 1.0f / item.type->inHands, "Your hands are full");
    }
    if (contains(registry.get<Carrier>(carrier).containers, to)) limitByStrength(registry, carrier, entity, each, room);
    return room;
}

Room roomToWear(const entt::registry& registry, entt::entity carrier, entt::entity entity) {
    const std::vector<entt::entity>& containers = registry.get<Carrier>(carrier).containers;
    if (contains(containers, entity)) return {1};
    const Wearable* wearable = registry.try_get<Wearable>(entity);
    if (!wearable) return {0, "You can't wear that. Drop it on a container"};
    for (entt::entity worn : containers) {
        const Wearable* other = registry.try_get<Wearable>(worn);
        if (other && other->slot == wearable->slot) return {0, "You already wear " + registry.get<Container>(worn).name};
    }
    Room room{1};
    limitByStrength(registry, carrier, entity, weightOf(registry, entity), room);
    return room;
}

// --- Actions

// Removes an item from wherever it is: a container, someone's body or the ground.
static void takeAway(entt::registry& registry, entt::entity item) {
    for (auto [entity, container] : registry.view<Container>().each()) std::erase(container.items, item);
    for (auto [entity, carrier] : registry.view<Carrier>().each()) std::erase(carrier.containers, item);
    registry.remove<Transform, Model>(item);
}

void putInside(entt::registry& registry, entt::entity carrier, entt::entity entity, entt::entity to) {
    if (contains(registry.get<Container>(to).items, entity)) return;
    int count = roomInside(registry, carrier, entity, to).count;
    if (count == 0) return;

    // Things that hold something stay on their own. The rest joins a stack of the same type.
    const ItemType* type = registry.get<Item>(entity).type;
    if (!registry.all_of<Container>(entity))
        for (entt::entity other : registry.get<Container>(to).items)
            if (registry.get<Item>(other).type == type) {
                registry.get<Item>(other).count += count;
                registry.get<Item>(entity).count -= count;
                if (registry.get<Item>(entity).count == 0) {
                    takeAway(registry, entity);
                    registry.destroy(entity);
                }
                return;
            }

    if (count < registry.get<Item>(entity).count) { // split the stack
        registry.get<Item>(entity).count -= count;
        entity = registry.create();
        registry.emplace<Item>(entity, type, count);
    }
    takeAway(registry, entity);
    registry.get<Container>(to).items.push_back(entity);
}

void wear(entt::registry& registry, entt::entity carrier, entt::entity item) {
    if (contains(registry.get<Carrier>(carrier).containers, item) || roomToWear(registry, carrier, item).count == 0) return;
    takeAway(registry, item);
    registry.get<Carrier>(carrier).containers.push_back(item);
}

std::string nameOf(const Item& item) {
    return item.count == 1 ? item.type->name : std::format("{} x{}", item.type->name, item.count);
}

bool isInReach(const entt::registry& registry, entt::entity carrier, entt::entity thing) {
    const float reach = 1.8f; // units
    return glm::distance(registry.get<Transform>(carrier).position, registry.get<Transform>(thing).position) < reach;
}

void putOnGround(entt::registry& registry, entt::entity item, glm::vec3 position, float angle) {
    takeAway(registry, item);
    registry.emplace<Transform>(item, position, glm::vec3(0, angle, 0));
    registry.emplace<Model>(item, &registry.get<Item>(item).type->mesh);
}
