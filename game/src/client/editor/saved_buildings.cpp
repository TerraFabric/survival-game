#include "saved_buildings.h"
#include "map_things.h"
#include "server/saved_world.h"
#include "shared/building.h"
#include "shared/components.h"
#include "shared/ground.h"
#include "shared/items.h"
#include "shared/squares.h"
#include <algorithm>
#include <engine/files.h>
#include <glm/gtc/constants.hpp>
#include <optional>
#include <set>
#include <stdexcept>

static const std::string ending = ".json";
static std::string folder() { return assetPath("data/saved_buildings/"); }

std::vector<std::string> savedBuildings() {
    std::vector<std::string> names = filesIn(folder(), ending);
    for (std::string& name : names) name.resize(name.size() - ending.size());
    std::sort(names.begin(), names.end());
    return names;
}

std::string nameProblem(const std::string& name) {
    const std::string others = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 -_";
    if (name.empty() || name.front() == ' ' || name.back() == ' ') return "Give it a name";
    return name.find_first_not_of(others) == std::string::npos ? "" : "Only letters, numbers, spaces, - and _";
}

static glm::vec2 turned(glm::vec2 way, int turns) {
    for (int i = 0; i < ((turns % 4) + 4) % 4; ++i) way = {way.y, -way.x};
    return way;
}

Transform placeInCopy(const Transform& transform, CopyPlace place) {
    const glm::vec2 way = glm::vec2(place.middle) + turned({transform.position.x, transform.position.z}, place.turns);
    return {{way.x, transform.position.y, way.y}, transform.angles + glm::vec3(0, glm::half_pi<float>() * float(place.turns), 0)};
}

static bool isBetween(const Transform& transform, glm::vec2 low, glm::vec2 high) {
    const glm::vec2 place(transform.position.x, transform.position.z);
    return glm::all(glm::greaterThanEqual(place, low)) && glm::all(glm::lessThanEqual(place, high));
}

// Two houses can share a wall. Then only one of them brings it.
static bool isThereAlready(const entt::registry& registry, const Building& building, glm::vec3 position) {
    const BuildingType& type = typeOf(building.id);
    for (auto [entity, other, transform] : registry.view<const Building, const Transform>().each()) {
        if (glm::distance(transform.position, position) >= 0.1f) continue;
        const BuildingType& there = typeOf(other.id);
        if (other.id == building.id || (there.holdsUp && type.holdsUp)) return true;
        if (there.holdsUp && !type.fits.empty() && there.opening != type.fits) return true; // that wall has no room for this window
    }
    return false;
}

// What is between the two corners goes to another world. Its place 0, 0 goes to the middle of the new place.
static void copy(const entt::registry& from, glm::vec2 low, glm::vec2 high, CopyPlace place, entt::registry& to) {
    // The ground, one kind after the other. The first kind is where nothing was painted
    const float perUnit = float(PaintedGround::perUnit);
    const glm::ivec2 first(glm::round(low * perUnit));
    const int side = int(glm::round(glm::max(high.x - low.x, high.y - low.y) * perUnit)); // tiles. More than it needs, if it isn't square
    const std::vector<GroundId> tiles = tilesFrom(from, first, side);
    std::set<GroundId> kinds(tiles.begin(), tiles.end());
    kinds.erase(GroundId{0});
    const glm::vec2 middle(place.middle), corner = middle + turned(low, place.turns), other = middle + turned(high, place.turns);
    for (GroundId kind : kinds)
        paintWhere(to, kind, glm::min(corner, other), glm::max(corner, other), [&](glm::vec2 at, GroundId) {
            const glm::vec2 old = turned(at - middle, -place.turns);
            const glm::ivec2 tile = glm::ivec2(glm::floor(old * perUnit)) - first;
            return glm::all(glm::greaterThan(old, low)) && glm::all(glm::lessThan(old, high)) && tiles[size_t(tile.y) * side + tile.x] == kind;
        });

    // The things, as text and back, because that already knows everything about them, such as what is in a crate
    entt::registry things;
    for (const auto& [square, text] : writeSquares(from, squaresBetween(low - 1.0f, high + 1.0f), 0)) readSquare(things, square, text, 0);
    std::vector<entt::entity> left;
    std::set<Square> squares;
    for (auto [entity, transform] : things.view<Transform>().each()) {
        const float edge = 0.1f; // units. A wall on the border belongs to it
        const bool isInside = isBetween(transform, low - edge, high + edge) && !things.all_of<PaintedGround>(entity);
        transform = placeInCopy(transform, place);
        const Building* building = things.try_get<Building>(entity);
        if (!isInside || (building && isThereAlready(to, *building, transform.position))) left.push_back(entity);
        else squares.insert(squareAt(transform.position));
    }
    for (entt::entity entity : left) destroyWithContents(things, entity);
    for (const auto& [square, text] : writeSquares(things, squares, 0)) readSquare(to, square, text, 0);
}

void saveBuilding(const entt::registry& world, glm::vec2 low, glm::vec2 high, const std::string& name) {
    if (const std::string problem = nameProblem(name); !problem.empty()) throw std::runtime_error(problem);
    const glm::ivec2 middle(glm::floor((low + high) / 2.0f));
    entt::registry building;
    copy(world, low, high, {-middle, 0}, building);
    std::set<Square> squares;
    for (auto [entity, transform] : building.view<const Transform>().each()) squares.insert(squareAt(transform.position));
    if (squares.empty()) throw std::runtime_error("There is nothing in this area");
    SavedWorld file;
    file.squares = writeSquares(building, squares, 0);
    makeFolder(folder());
    writeFile(folder() + name + ending, writeWorldFile(file));
}

void readBuilding(const std::string& name, entt::registry& building) {
    for (const auto& [square, text] : readWorldFile(readFile(folder() + name + ending)).squares) readSquare(building, square, text, 0);
}

// Where its walls and floors are in the copy. Nothing if it has none, such as a garden.
struct Area {
    glm::vec2 low, high;
};
static std::optional<Area> areaOf(const entt::registry& building, CopyPlace place) {
    std::optional<Area> area;
    for (auto [entity, part, transform] : building.view<const Building, const Transform>().each()) {
        const glm::vec3 position = placeInCopy(transform, place).position;
        const glm::vec2 at(position.x, position.z);
        area = area ? Area{glm::min(area->low, at), glm::max(area->high, at)} : Area{at, at};
    }
    return area;
}

std::string copyProblem(const entt::registry& world, const entt::registry& building, CopyPlace place) {
    if (glm::max(glm::abs(place.middle.x), glm::abs(place.middle.y)) > int(mapSize - largestSaved) / 2) return "Too close to the edge of the map";
    const std::optional<Area> area = areaOf(building, place);
    if (!area) return "";
    const float edge = 0.2f; // units. What is on the border can be a wall that both share
    for (auto [entity, transform] : world.view<const Transform>().each())
        if (world.any_of<Building, Blueprint, Prop>(entity) && !isWild(world, entity) && isBetween(transform, area->low + edge, area->high - edge)) return "Something is in the way";
    return "";
}

void addCopy(entt::registry& world, const entt::registry& building, CopyPlace place, bool clears) {
    if (const std::optional<Area> area = areaOf(building, place); area && clears) {
        std::vector<entt::entity> wild;
        for (auto [entity, transform] : world.view<const Transform>().each())
            if (isWild(world, entity) && isBetween(transform, area->low - 1.0f, area->high + 1.0f)) wild.push_back(entity);
        for (entt::entity entity : wild) removeThing(world, entity);
    }
    const glm::vec2 most(largestSaved / 2 + 1); // its middle is on a whole unit, so one side can be a bit longer
    copy(building, -most, most, place, world);
}
