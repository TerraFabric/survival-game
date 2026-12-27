#include "map.h"
#include "shared/components.h"
#include "shared/items.h"
#include "shared/stations.h"
#include <engine/physics/collider.h>
#include <engine/scene/components.h>

static entt::entity add(entt::registry& registry, Prop::Kind kind, glm::vec3 position, float angle = 0) {
    entt::entity entity = registry.create();
    registry.emplace<Transform>(entity, position, glm::vec3(0, angle, 0));
    registry.emplace<Prop>(entity, kind);
    return entity;
}

static void addTree(entt::registry& registry, glm::vec3 position, float angle = 0) {
    entt::entity tree = add(registry, Prop::Tree, position, angle);
    registry.emplace<Collider>(tree, Collider{.radius = 0.25f}); // only the trunk, so you can walk under the leaves
}

static void addFence(entt::registry& registry, glm::vec3 position, float angle = 0) {
    entt::entity fence = add(registry, Prop::Fence, position, angle);
    registry.emplace<Collider>(fence, Collider{.halfSize = {2.0f, 0.12f}});
    registry.emplace<Vaultable>(fence);
}

void buildMap(entt::registry& registry) {
    entt::entity windmill = add(registry, Prop::Windmill, {-4.5f, 0, -3.0f}, 0.35f);
    registry.emplace<Collider>(windmill, Collider{.halfSize = {1.35f, 1.35f}});

    // Along the front of the path, with a gap to walk through.
    addFence(registry, {4.0f, 0, 8.0f}, 0.15f);
    addFence(registry, {7.9f, 0, 7.4f}, 0.15f);
    addFence(registry, {-7.0f, 0, 12.0f}, 0.45f);

    addTree(registry, {-11.5f, 0, -4.5f});
    addTree(registry, {9.0f, 0, -7.5f}, 2.0f);
    addTree(registry, {12.5f, 0, -3.5f}, 4.0f);

    add(registry, Prop::Bush, {-7.8f, 0, 3.0f});
    add(registry, Prop::Bush, {0.5f, 0, 7.0f}, 1.5f);
    add(registry, Prop::Bush, {5.5f, 0, -5.0f}, 3.0f);
    add(registry, Prop::Bush, {-1.0f, 0, -8.0f}, 4.0f);

    // Dark ones close to the camera frame the picture.
    add(registry, Prop::DarkBush, {10.5f, 0, 9.5f});
    add(registry, Prop::DarkBush, {12.0f, 0, 11.0f}, 2.0f);
    add(registry, Prop::DarkBush, {-3.0f, 0, 12.5f}, 1.0f);
    add(registry, Prop::DarkBush, {-6.5f, 0, -3.6f}, 2.5f);

    // Something of everything to try the inventory, close to where the players start.
    entt::entity crate = add(registry, Prop::Crate, {-2.0f, 0, 1.0f}, 0.2f);
    registry.emplace<Collider>(crate, Collider{.halfSize = {0.5f, 0.35f}});
    registry.emplace<Container>(crate, "Crate", 60.0f, Size::Large).items = {
        addItem(registry, findItem("hammer"), 1), addItem(registry, findItem("nails"), 150), addItem(registry, findItem("food"), 4)};

    // To try crafting: a workbench, a furnace with metal to melt, and an anvil.
    addStation(registry, findStation("workbench"), {4.4f, 0, -1.4f});
    addStation(registry, findStation("furnace"), {6.6f, 0, -1.6f});
    addStation(registry, findStation("anvil"), {5.8f, 0, 0.8f}, 0.3f);
    putOnGround(registry, addItem(registry, findItem("scrap_metal"), 30), {7.4f, 0, 0.2f}, 0.5f);
    putOnGround(registry, addItem(registry, findItem("log"), 1), {3.0f, 0, 2.6f}, 1.2f);
    putOnGround(registry, addItem(registry, findItem("log"), 1), {3.4f, 0, 2.4f}, 1.3f);

    putOnGround(registry, addItem(registry, findItem("log"), 1), {1.6f, 0, 1.6f}, 0.3f);
    putOnGround(registry, addItem(registry, findItem("log"), 1), {1.9f, 0, 2.1f}, 0.2f);
    putOnGround(registry, addItem(registry, findItem("plank"), 6), {2.2f, 0, 0.6f}, -0.2f);
    putOnGround(registry, addItem(registry, findItem("nails"), 50), {0.6f, 0, 1.3f});
    putOnGround(registry, addItem(registry, findItem("axe"), 1), {-0.6f, 0, 1.8f}, 0.5f);
}
