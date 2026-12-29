#include "map.h"
#include "houses.h"
#include "saved_world.h"
#include "zombies.h"
#include "shared/components.h"
#include "shared/ground.h"
#include "shared/items.h"
#include "shared/building.h"
#include "shared/placing.h"
#include "shared/plants.h"
#include "shared/trees.h"
#include <engine/files.h>
#include <engine/physics/collider.h>
#include <engine/scene/components.h>
#include <cstdio>
#include <iterator>
#include <random>
#include <set>
#include <vector>

static const float firstMapSize = 64; // units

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
    std::uniform_real_distribution<float> anywhere(-firstMapSize / 2 + 3, firstMapSize / 2 - 3), angle(0, 6.28f);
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
    std::uniform_real_distribution<float> anywhere(-firstMapSize / 2 + 2, firstMapSize / 2 - 2), angle(0, 6.28f);
    std::vector<glm::vec3> places;
    for (int tries = 0; tries < 300 && places.size() < 40; ++tries) {
        glm::vec3 place(anywhere(random), 0, anywhere(random));
        bool good = glm::length(place) > 17 && place.z > -firstMapSize / 2 + 5 && !isCloseToHouse(registry, place, 4.5f); // players can't get closer to the back edge
        for (glm::vec3 other : places) good &= glm::distance(place, other) > 3.5f;
        if (!good) continue;
        places.push_back(place);
        addTree(registry, findTree("tree"), place, angle(random));
    }
}

// Sticks under the trees and stones between them, for the first tools. Also the same places every time.
static void addForestFloor(entt::registry& registry) {
    std::mt19937 random(11);
    std::uniform_real_distribution<float> anywhere(-firstMapSize / 2 + 3, firstMapSize / 2 - 3), angle(0, 6.28f), away(0.7f, 2.0f);
    std::vector<glm::vec3> trees;
    for (auto [entity, tree, transform] : registry.view<Tree, Transform>().each()) trees.push_back(transform.position);
    for (glm::vec3 tree : trees) {
        const float side = angle(random), distance = away(random);
        const glm::vec3 place = tree + distance * glm::vec3(glm::cos(side), 0, glm::sin(side));
        if (!isCloseToHouse(registry, place, 1)) putOnGround(registry, addItem(registry, findItem("stick"), 1), place, angle(random));
    }
    int left = 30;
    for (int tries = 0; tries < 300 && left > 0; ++tries) {
        const glm::vec3 place(anywhere(random), 0, anywhere(random));
        bool good = glm::length(place) > 10 && !isCloseToHouse(registry, place, 1);
        for (glm::vec3 tree : trees) good &= glm::distance(place, tree) > 0.6f;
        if (!good) continue;
        putOnGround(registry, addItem(registry, findItem("stone"), 1), place, angle(random));
        --left;
    }
}

// What was thrown out around the houses. Also the same places every time.
static void addScrap(entt::registry& registry) {
    std::mt19937 random(5);
    std::uniform_real_distribution<float> anywhere(-firstMapSize / 2 + 3, firstMapSize / 2 - 3), angle(0, 6.28f);
    int left = 32;
    for (int tries = 0; tries < 2000 && left > 0; ++tries) {
        const glm::vec3 place(anywhere(random), 0, anywhere(random));
        if (!isCloseToHouse(registry, place, 4.5f) || isCloseToHouse(registry, place, 2)) continue;
        putOnGround(registry, addItem(registry, findItem("scrap_metal"), 1 + left % 3), place, angle(random));
        --left;
    }
}

// A path from the left to the right, with puddles.
static void addPath(entt::registry& registry) {
    const glm::vec2 places[] = {{-32, 20.8f}, {-28, 18.5f}, {-24, 15.9f}, {-20, 14.1f}, {-16, 12.7f}, {-12, 10}, {-8, 6.8f}, {-4, 4.1f}, {0, 2.7f}, {4, 1.2f}, {8, -1.4f},
                                {12, -4.4f}, {16, -6.6f}, {20, -7.9f}, {24, -9.9f}, {28, -13.1f}, {32, -15.6f}}; // x and z
    for (size_t i = 0; i + 1 < std::size(places); ++i)
        for (float along = 0; along < 1; along += 0.05f) {
            const glm::vec2 middle = glm::mix(places[i], places[i + 1], along);
            paint(registry, {findGround("dirt"), 1.2f, true}, {middle.x, 0, middle.y});
        }
    for (glm::vec3 puddle : {glm::vec3(-9.5f, 0, 7.9f), glm::vec3(3.2f, 0, 1.4f), glm::vec3(8, 0, -1.6f)})
        for (float side : {-0.4f, 0.0f, 0.4f}) paint(registry, {findGround("puddle"), 0.4f, true}, puddle + glm::vec3(side, 0, 0));
}

static void buildFirstMap(entt::registry& registry) {
    addPath(registry);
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
    addForestFloor(registry);
    addScrap(registry);

    addPlant(registry, findPlant("berry_bush"), {-7.8f, 0, 3.0f});
    addPlant(registry, findPlant("berry_bush"), {0.5f, 0, 7.0f}, 1.5f);
    addPlant(registry, findPlant("berry_bush"), {5.5f, 0, -5.0f}, 3.0f);
    addPlant(registry, findPlant("berry_bush"), {-1.0f, 0, -8.0f}, 4.0f);

    // Dark ones close to the camera frame the picture.
    addProp(registry, Prop::DarkBush, {10.5f, 0, 9.5f});
    addProp(registry, Prop::DarkBush, {12.0f, 0, 11.0f}, 2.0f);
    addProp(registry, Prop::DarkBush, {-3.0f, 0, 12.5f}, 1.0f);
    addProp(registry, Prop::DarkBush, {-6.5f, 0, -3.6f}, 2.5f);

    // Items to try, close to where the players start.
    entt::entity crate = addBuilding(registry, findBuilding("crate"), {-2.0f, 0, 1.0f}, 0.2f);
    registry.get<Container>(crate).items = {
        addItem(registry, findItem("water_bottle"), 2), addItem(registry, findItem("empty_bottle"), 1),
        addItem(registry, findItem("can_opener"), 1), addItem(registry, findItem("canned_beans"), 1),
        addItem(registry, findItem("canned_peaches"), 1), addItem(registry, findItem("canned_tuna"), 1),
        addItem(registry, findItem("chocolate"), 1), addItem(registry, findItem("cereal"), 1), addItem(registry, findItem("chips"), 1),
        addItem(registry, findItem("beef_jerky"), 1), addItem(registry, findItem("crackers"), 1)};
    putOnGround(registry, addItem(registry, findItem("water_bottle"), 1), {-0.6f, 0, 1.8f});
    putOnGround(registry, addItem(registry, findItem("empty_bottle"), 1), {0.2f, 0, 1.8f});
    putOnGround(registry, addItem(registry, findItem("medium_backpack"), 1), {-3.2f, 0, 2.2f}, 0.4f);
    putOnGround(registry, addItem(registry, findItem("large_backpack"), 1), {-2.4f, 0, 2.6f}, -0.3f);

    // For a stone axe, and to build something.
    putOnGround(registry, addItem(registry, findItem("stick"), 2), {1.4f, 0, 1.6f}, 0.3f);
    putOnGround(registry, addItem(registry, findItem("stone"), 5), {2.2f, 0, 1.4f});
    putOnGround(registry, addItem(registry, findItem("rope"), 2), {2.9f, 0, 1.7f});
    putOnGround(registry, addItem(registry, findItem("hammer"), 1), {1.5f, 0, 2.5f}, 0.5f);
    putOnGround(registry, addItem(registry, findItem("nails"), 150), {2.2f, 0, 2.4f});
    putOnGround(registry, addItem(registry, findItem("axe"), 1), {3.0f, 0, 2.6f}, 0.5f);

    // For wounds.
    putOnGround(registry, addItem(registry, findItem("rag"), 6), {-0.6f, 0, 3.0f}, 0.3f);
    putOnGround(registry, addItem(registry, findItem("bandage"), 3), {0.0f, 0, 3.0f});
    putOnGround(registry, addItem(registry, findItem("disinfectant"), 2), {0.6f, 0, 3.0f});
    putOnGround(registry, addItem(registry, findItem("suture_kit"), 2), {-0.6f, 0, 3.7f}, 0.2f);
    putOnGround(registry, addItem(registry, findItem("splint"), 2), {0.0f, 0, 3.7f}, 0.4f);
    putOnGround(registry, addItem(registry, findItem("painkillers"), 4), {0.6f, 0, 3.7f});

    // For light.
    putOnGround(registry, addItem(registry, findItem("matches"), 20), {1.5f, 0, 3.3f}, 0.3f);
    putOnGround(registry, addItem(registry, findItem("torch"), 1), {2.2f, 0, 3.3f}, 0.4f);
    putOnGround(registry, addItem(registry, findItem("lantern"), 1), {2.9f, 0, 3.4f});
    putOnGround(registry, addItem(registry, findItem("lamp_oil"), 1), {3.4f, 0, 3.4f});

    // Weapons.
    putOnGround(registry, addItem(registry, findItem("knife"), 1), {1.5f, 0, 4.1f}, 0.3f);
    putOnGround(registry, addItem(registry, findItem("club"), 1), {2.5f, 0, 4.1f}, 0.2f);
    putOnGround(registry, addItem(registry, findItem("nailed_club"), 1), {1.7f, 0, 4.8f}, 0.2f);
    putOnGround(registry, addItem(registry, findItem("baseball_bat"), 1), {2.9f, 0, 4.8f}, 0.2f);

    // To try them on: one zombie, on the other side of the fences.
    addZombie(registry, findZombie("zombie"), {{3.0f, 0, 21.0f}, {0, 2.0f, 0}});

    // For metal: enough for a furnace, an anvil and some tools.
    putOnGround(registry, addItem(registry, findItem("scrap_metal"), 40), {5.2f, 0, 2.2f}, 0.3f);
    putOnGround(registry, addItem(registry, findItem("metal_plate"), 4), {6.2f, 0, 2.4f}, 0.2f);
    putOnGround(registry, addItem(registry, findItem("stone_hammer"), 1), {5.2f, 0, 3.0f}, 0.3f);
    putOnGround(registry, addItem(registry, findItem("saw"), 1), {6.2f, 0, 3.2f}, 0.2f);
    putOnGround(registry, addItem(registry, findItem("stone"), 10), {7.1f, 0, 2.6f});

    // To sharpen, repair, and put a new handle on a tool.
    putOnGround(registry, addItem(registry, findItem("whetstone"), 1), {5.2f, 0, 3.8f}, 0.3f);
    putOnGround(registry, addItem(registry, findItem("metal_file"), 1), {6.0f, 0, 3.9f}, 0.2f);
    putOnGround(registry, addItem(registry, findItem("duct_tape"), 3), {6.8f, 0, 3.8f});
    putOnGround(registry, addItem(registry, findItem("wood_glue"), 2), {5.2f, 0, 4.5f}, 0.4f);
    putOnGround(registry, addItem(registry, findItem("epoxy"), 2), {5.9f, 0, 4.6f}, 0.2f);
    putOnGround(registry, addItem(registry, findItem("handle"), 2), {6.8f, 0, 4.5f}, 0.2f);
    putOnGround(registry, addItem(registry, findItem("axe_head"), 1), {5.2f, 0, 5.2f});
    putOnGround(registry, addItem(registry, findItem("hammer_head"), 1), {6.0f, 0, 5.3f});

    entt::entity uniforms = addBuilding(registry, findBuilding("crate"), {-4.8f, 0, 2.2f}, 0.2f);
    for (const char* id : {"police_shirt", "police_trousers", "police_cap", "firefighter_jacket", "firefighter_trousers", "firefighter_helmet", "military_jacket",
                           "military_trousers", "military_helmet", "scrubs", "scrubs_trousers", "chef_jacket", "chef_hat"})
        registry.get<Container>(uniforms).items.push_back(addItem(registry, findItem(id), 1));
    entt::entity clothes = addBuilding(registry, findBuilding("crate"), {-3.4f, 0, 0.6f}, 0.2f);
    for (const char* id : {"t_shirt", "jacket", "coat", "cargo_trousers", "shorts", "shoes", "sneakers", "slippers", "cap", "beanie", "straw_hat"})
        registry.get<Container>(clothes).items.push_back(addItem(registry, findItem(id), 1));

    // To try crafting: a workbench, a furnace and an anvil.
    addBuilding(registry, findBuilding("workbench"), {4.4f, 0, -1.4f});
    addBuilding(registry, findBuilding("furnace"), {6.6f, 0, -1.6f});
    addBuilding(registry, findBuilding("anvil"), {5.8f, 0, 0.8f}, 0.3f);
    addBuilding(registry, findBuilding("grindstone"), {8.4f, 0, 0.6f}, 0.3f); // to sharpen tools
    addBuilding(registry, findBuilding("well"), {1.0f, 0, -4.4f}); // to fill bottles
    addBuilding(registry, findBuilding("bed"), {-5.4f, 0, 0.6f}, 0.2f);
    addBuilding(registry, findBuilding("campfire"), {-1.5f, 0, -2.6f});
}

const SquareTexts& firstMap() {
    static const SquareTexts texts = [] {
        const std::set<Square> middle{{-1, -1}, {0, -1}, {-1, 0}, {0, 0}};
        entt::registry registry;
        registry.ctx().emplace<LoadedSquares>(middle);
        buildFirstMap(registry);
        return writeSquares(registry, middle, 0);
    }();
    return texts;
}

// --- The files of the map editor

static const std::string ending = ".json";
static std::string mapFolder() { return assetPath("data/map/"); }
static std::string fileName(Square square) { return std::to_string(square.x) + "_" + std::to_string(square.z) + ending; }
static std::string markFile() { return mapFolder() + "saved.txt"; } // or an empty map would look like none

bool hasSavedMap() { return fileExists(markFile()); }

std::string mapSquare(Square square) {
    const std::string file = mapFolder() + fileName(square);
    if (hasSavedMap()) return fileExists(file) ? readFile(file) : "";
    const auto found = firstMap().find(square);
    return found == firstMap().end() ? "" : found->second;
}

static std::vector<Square> savedSquares() {
    std::vector<Square> squares;
    for (const std::string& name : filesIn(mapFolder(), ending))
        if (Square square{}; std::sscanf(name.c_str(), "%d_%d", &square.x, &square.z) == 2 && name == fileName(square)) squares.push_back(square);
    return squares;
}

SquareTexts readMap() {
    if (!hasSavedMap()) return firstMap();
    SquareTexts texts;
    for (Square square : savedSquares()) texts[square] = readFile(mapFolder() + fileName(square));
    return texts;
}

void saveMap(const SquareTexts& changed) {
    makeFolder(mapFolder());
    SquareTexts all = changed;
    if (!hasSavedMap()) all.insert(firstMap().begin(), firstMap().end()); // the rest of it, or it would be gone
    for (const auto& [square, text] : all) {
        const std::string file = mapFolder() + fileName(square);
        if (!text.empty()) writeFile(file, text);
        else if (fileExists(file)) removeFile(file);
    }
    writeFile(markFile(), "The map is made with the map editor. Each file is a square of 64 x 64 units, named after its place.\n");
}
