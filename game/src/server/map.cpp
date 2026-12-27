#include "map.h"
#include "houses.h"
#include "shared/components.h"
#include "shared/items.h"
#include "shared/building.h"
#include "shared/placing.h"
#include "shared/plants.h"
#include "shared/trees.h"
#include <engine/physics/collider.h>
#include <engine/scene/components.h>
#include <random>

entt::entity addProp(entt::registry& registry, Prop::Kind kind, glm::vec3 position, float angle) {
    entt::entity entity = registry.create();
    registry.emplace<Transform>(entity, position, glm::vec3(0, angle, 0));
    registry.emplace<Prop>(entity, kind);
    if (kind == Prop::Windmill) registry.emplace<Collider>(entity, Collider{.halfSize = {1.35f, 1.35f}});
    return entity;
}

entt::entity addTree(entt::registry& registry, TreeId id, glm::vec3 position, float angle) {
    entt::entity tree = registry.create();
    registry.emplace<Transform>(tree, position, glm::vec3(0, angle, 0));
    registry.emplace<Tree>(tree, id);
    registry.emplace<Collider>(tree, Collider{.radius = 0.25f}); // only the trunk, so you can walk under the leaves
    return tree;
}

entt::entity addPlant(entt::registry& registry, PlantId id, glm::vec3 position, float angle) {
    entt::entity plant = registry.create();
    registry.emplace<Transform>(plant, position, glm::vec3(0, angle, 0));
    registry.emplace<Plant>(plant, id);
    return plant;
}

// Between the trees, so there is a reason to go there. Also the same places every time.
static void addForestBushes(entt::registry& registry) {
    std::mt19937 random(7);
    std::uniform_real_distribution<float> anywhere(-mapSize / 2 + 3, mapSize / 2 - 3), angle(0, 6.28f);
    std::vector<glm::vec3> taken;
    for (auto [entity, tree, transform] : registry.view<Tree, Transform>().each()) taken.push_back(transform.position);
    int left = 10;
    for (int tries = 0; tries < 300 && left > 0; ++tries) {
        glm::vec3 place(anywhere(random), 0, anywhere(random));
        bool good = glm::length(place) > 15 && !isCloseToHouse(registry, place, 3);
        for (glm::vec3 other : taken) good &= glm::distance(place, other) > 2.0f;
        if (!good) continue;
        taken.push_back(place);
        addPlant(registry, findPlant("berry_bush"), place, angle(random));
        --left;
    }
}

// Around the middle of the map, which stays open. The same places every time.
static void addForest(entt::registry& registry) {
    std::mt19937 random(3);
    std::uniform_real_distribution<float> anywhere(-mapSize / 2 + 2, mapSize / 2 - 2), angle(0, 6.28f);
    std::vector<glm::vec3> places;
    for (int tries = 0; tries < 300 && places.size() < 40; ++tries) {
        glm::vec3 place(anywhere(random), 0, anywhere(random));
        bool good = glm::length(place) > 17 && place.z > -mapSize / 2 + 5 && !isCloseToHouse(registry, place, 4.5f); // players can't get closer to the back edge
        for (glm::vec3 other : places) good &= glm::distance(place, other) > 3.5f;
        if (!good) continue;
        places.push_back(place);
        addTree(registry, findTree("tree"), place, angle(random));
    }
}

void buildMap(entt::registry& registry) {
    addProp(registry, Prop::Windmill, {-4.5f, 0, -3.0f}, 0.35f);

    // Along the front of the path, with a gap to walk through.
    addBuilding(registry, findBuilding("fence"), {4.0f, 0, 8.0f}, 0.15f);
    addBuilding(registry, findBuilding("fence"), {7.9f, 0, 7.4f}, 0.15f);
    addBuilding(registry, findBuilding("fence"), {-7.0f, 0, 12.0f}, 0.45f);

    addTree(registry, findTree("tree"), {-11.5f, 0, -4.5f});
    addTree(registry, findTree("tree"), {9.0f, 0, -7.5f}, 2.0f);
    addTree(registry, findTree("tree"), {12.5f, 0, -3.5f}, 4.0f);
    addHouses(registry); // before the forest, which stays away from them
    addForest(registry);
    addForestBushes(registry);

    addPlant(registry, findPlant("berry_bush"), {-7.8f, 0, 3.0f});
    addPlant(registry, findPlant("berry_bush"), {0.5f, 0, 7.0f}, 1.5f);
    addPlant(registry, findPlant("berry_bush"), {5.5f, 0, -5.0f}, 3.0f);
    addPlant(registry, findPlant("berry_bush"), {-1.0f, 0, -8.0f}, 4.0f);

    // Dark ones close to the camera frame the picture.
    addProp(registry, Prop::DarkBush, {10.5f, 0, 9.5f});
    addProp(registry, Prop::DarkBush, {12.0f, 0, 11.0f}, 2.0f);
    addProp(registry, Prop::DarkBush, {-3.0f, 0, 12.5f}, 1.0f);
    addProp(registry, Prop::DarkBush, {-6.5f, 0, -3.6f}, 2.5f);

    // Something of everything to try the inventory, close to where the players start.
    entt::entity crate = addBuilding(registry, findBuilding("crate"), {-2.0f, 0, 1.0f}, 0.2f);
    registry.get<Container>(crate).items = {
        addItem(registry, findItem("hammer"), 1), addItem(registry, findItem("nails"), 150), addItem(registry, findItem("food"), 4),
        addItem(registry, findItem("empty_bottle"), 2), addItem(registry, findItem("chocolate"), 2),
        addItem(registry, findItem("comic"), 1), addItem(registry, findItem("whiskey"), 1),
        addItem(registry, findItem("torch"), 1), addItem(registry, findItem("torch"), 1), addItem(registry, findItem("lantern"), 1),
        addItem(registry, findItem("lamp_oil"), 2), addItem(registry, findItem("bandage"), 3),
        addItem(registry, findItem("suture_kit"), 1), addItem(registry, findItem("painkillers"), 4)};

    // Other clothes, to try them on.
    putOnGround(registry, addItem(registry, findItem("jacket"), 1), {-3.2f, 0, 2.2f}, 0.4f);
    putOnGround(registry, addItem(registry, findItem("cargo_trousers"), 1), {-2.4f, 0, 2.6f}, -0.3f);
    putOnGround(registry, addItem(registry, findItem("cap"), 1), {-3.1f, 0, 3.0f}, 0.8f);

    // To try crafting: a workbench, a furnace with metal to melt, and an anvil.
    addBuilding(registry, findBuilding("workbench"), {4.4f, 0, -1.4f});
    addBuilding(registry, findBuilding("furnace"), {6.6f, 0, -1.6f});
    addBuilding(registry, findBuilding("anvil"), {5.8f, 0, 0.8f}, 0.3f);
    addBuilding(registry, findBuilding("well"), {1.0f, 0, -4.4f}); // to fill bottles
    addBuilding(registry, findBuilding("bed"), {-5.4f, 0, 0.6f}, 0.2f);
    addBuilding(registry, findBuilding("campfire"), {-1.5f, 0, -2.6f});
    // Something to read: on the workbench, next to the furnace, and close to where the players start.
    glm::vec3 onWorkbench(4.2f, 5, -1.4f);
    onWorkbench.y = surfaceUnder(registry, onWorkbench);
    putOnGround(registry, addItem(registry, findItem("smith_magazine"), 1), onWorkbench, 0.3f);
    putOnGround(registry, addItem(registry, findItem("metal_magazine"), 1), {8.2f, 0, -0.6f}, -0.4f);
    putOnGround(registry, addItem(registry, findItem("wood_magazine"), 1), {-1.2f, 0, 2.4f}, 0.6f);
    putOnGround(registry, addItem(registry, findItem("scrap_metal"), 100), {7.4f, 0, 0.2f}, 0.5f);
    putOnGround(registry, addItem(registry, findItem("log"), 1), {3.0f, 0, 2.6f}, 1.2f);
    putOnGround(registry, addItem(registry, findItem("log"), 1), {3.4f, 0, 2.4f}, 1.3f);

    putOnGround(registry, addItem(registry, findItem("log"), 1), {1.6f, 0, 1.6f}, 0.3f);
    putOnGround(registry, addItem(registry, findItem("log"), 1), {1.9f, 0, 2.1f}, 0.2f);
    putOnGround(registry, addItem(registry, findItem("plank"), 6), {2.2f, 0, 0.6f}, -0.2f);
    putOnGround(registry, addItem(registry, findItem("nails"), 50), {0.6f, 0, 1.3f});
    putOnGround(registry, addItem(registry, findItem("axe"), 1), {-0.6f, 0, 1.8f}, 0.5f);
}
