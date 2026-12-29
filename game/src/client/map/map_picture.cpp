#include "map_picture.h"
#include "map_buildings.h"
#include "server/map.h"
#include "server/saved_world.h"
#include "shared/building.h"
#include "shared/ground.h"
#include "shared/items.h"
#include "shared/trees.h"
#include <algorithm>
#include <chrono>
#include <engine/scene/components.h>
#include <exception>
#include <set>
#include <utility>

static const int sheetSide = PaintedGround::side; // pixels at the closest zoom: one for each tile of the ground
static const float pixelsPerUnit = PaintedGround::perUnit;

static const glm::vec3 fieldColor(0.86f, 0.84f, 0.75f), forestColor(0.74f, 0.77f, 0.64f);
static const float amongTrees = 9; // units
static const int treesOfForest = 7; // so many that close make a place a forest. A few trees in a garden are not on the map

static glm::u8vec4 toPixel(glm::vec3 color) { return glm::u8vec4(color * 255.0f + 0.5f, 255); }

void MapPicture::fill(Image& image, glm::vec2 corner, const Mark& mark, glm::vec3 color) {
    const glm::vec2 half = glm::max(mark.half, 0.5f / pixelsPerUnit); // at least one pixel wide
    // A bit to the side, or something thin that lies exactly between two pixels would get both or none.
    const glm::vec2 middle = mark.middle - corner - 0.25f / pixelsPerUnit;
    const float far = glm::length(half);
    const glm::vec2 right(glm::cos(mark.angle), -glm::sin(mark.angle)), front(glm::sin(mark.angle), glm::cos(mark.angle));
    const glm::ivec2 low = glm::max(glm::ivec2(glm::floor((middle - far) * pixelsPerUnit)), 0);
    const glm::ivec2 high = glm::min(glm::ivec2(glm::ceil((middle + far) * pixelsPerUnit)), sheetSide - 1);
    for (int y = low.y; y <= high.y; ++y)
        for (int x = low.x; x <= high.x; ++x) {
            const glm::vec2 way = (glm::vec2(x, y) + 0.5f) / pixelsPerUnit - middle;
            const glm::vec2 away = glm::abs(glm::vec2(glm::dot(way, right), glm::dot(way, front))) / half;
            if (glm::max(away.x, away.y) <= 1) image.pixels[size_t(y) * sheetSide + x] = toPixel(color);
        }
}

// Adds one for each pixel that is close to this tree.
static void countTree(std::vector<int>& near, glm::vec2 tree) {
    const glm::ivec2 low = glm::max(glm::ivec2(glm::floor((tree - amongTrees) * pixelsPerUnit)), 0);
    const glm::ivec2 high = glm::min(glm::ivec2(glm::ceil((tree + amongTrees) * pixelsPerUnit)), sheetSide - 1);
    for (int y = low.y; y <= high.y; ++y)
        for (int x = low.x; x <= high.x; ++x)
            if (glm::distance((glm::vec2(x, y) + 0.5f) / pixelsPerUnit, tree) < amongTrees) ++near[size_t(y) * sheetSide + x];
}

static Image halfAsLarge(const Image& image) {
    Image small(image.width / 2, image.height / 2);
    for (int y = 0; y < small.height; ++y)
        for (int x = 0; x < small.width; ++x) {
            glm::ivec4 sum(2); // to round it
            for (int i = 0; i < 4; ++i) sum += glm::ivec4(image.pixels[size_t(2 * y + i / 2) * image.width + 2 * x + i % 2]);
            small.pixels[size_t(y) * small.width + x] = glm::u8vec4(sum / 4);
        }
    return small;
}

// It has a registry of its own, and the types from the data files never change while playing.
MapPicture::Things MapPicture::read(Square square) {
    entt::registry registry;
    readSquare(registry, square, mapSquare(square), 0);
    Things things;
    for (auto [entity, ground] : registry.view<const PaintedGround>().each()) things.ground = ground.tiles;
    for (auto [entity, tree, transform] : registry.view<const Tree, const Transform>().each())
        things.trees.push_back({transform.position.x, transform.position.z});
    for (auto [entity, building, transform] : registry.view<const Building, const Transform>().each()) {
        const BuildingType& type = typeOf(building.id);
        const glm::vec2 place(transform.position.x, transform.position.z);
        if (type.floor && transform.position.y < 0.5f) things.floors.push_back({place, type.collider.halfSize, transform.angles.y});
        things.signs.push_back({place, type.id});
        if (const Container* container = registry.try_get<Container>(entity))
            for (entt::entity item : container->items) things.signs.push_back({place, registry.get<Item>(item).type().id});
    }
    return things;
}

const MapPicture::Things& MapPicture::thingsOf(Square square) {
    const auto found = things.find(square);
    if (found != things.end()) return found->second;
    try {
        return things[square] = read(square);
    } catch (const std::exception&) { // a broken file is a problem for who walks there. Here it is only an empty place
        return things[square] = {};
    }
}

// Floors that lie next to each other are one building.
void MapPicture::drawBuildings(Image& image, glm::vec2 corner, const std::vector<const Things*>& all) {
    std::map<std::pair<int, int>, const Mark*> left; // the floors that belong to no building yet, by their middle
    std::multimap<std::pair<int, int>, const Sign*> signs;
    auto key = [](glm::vec2 place) { return std::pair(int(glm::round(place.x)), int(glm::round(place.y))); };
    for (const Things* things : all) {
        for (const Mark& floor : things->floors) left[key(floor.middle)] = &floor;
        for (const Sign& sign : things->signs) signs.emplace(key(sign.place), &sign);
    }
    while (!left.empty()) {
        std::vector<const Mark*> floors{left.begin()->second};
        left.erase(left.begin());
        std::set<std::string> things;
        for (size_t i = 0; i < floors.size(); ++i) { // it grows meanwhile
            const auto [x, z] = key(floors[i]->middle);
            for (int side = -1; side <= 1; ++side)
                for (int front = -1; front <= 1; ++front) {
                    const auto [first, last] = signs.equal_range({x + side, z + front});
                    for (auto sign = first; sign != last; ++sign) things.insert(sign->second->id);
                }
            for (const std::pair<int, int> next : {std::pair(x - 2, z), std::pair(x + 2, z), std::pair(x, z - 2), std::pair(x, z + 2)})
                if (const auto found = left.find(next); found != left.end()) {
                    floors.push_back(found->second);
                    left.erase(found);
                }
        }
        const glm::vec3 color = mapBuildingWith(things).color;
        for (const Mark* floor : floors) fill(image, corner, *floor, color);
    }
}

MapPicture::Sheet MapPicture::draw(Square square) {
    const glm::vec2 corner = glm::vec2(square.x, square.z) * squareSize;
    const Things& ours = thingsOf(square);
    bool isEmpty = ours.ground.empty();
    std::vector<const Things*> all; // also of the squares around it
    for (Square other : squaresAround(square)) {
        all.push_back(&thingsOf(other)); // a std::map never moves what is in it
        isEmpty &= all.back()->trees.empty() && all.back()->floors.empty();
    }
    if (isEmpty) return {};

    Image image(sheetSide, sheetSide);
    std::fill(image.pixels.begin(), image.pixels.end(), toPixel(fieldColor));
    std::vector<int> near(image.pixels.size()); // trees, for each pixel
    for (const Things* some : all)
        for (glm::vec2 tree : some->trees) countTree(near, tree - corner);
    for (size_t i = 0; i < near.size(); ++i)
        if (near[i] >= treesOfForest) image.pixels[i] = toPixel(forestColor);
    for (size_t i = 0; i < ours.ground.size(); ++i)
        if (const std::optional<glm::vec3>& color = typeOf(ours.ground[i]).mapColor) image.pixels[i] = toPixel(*color);
    drawBuildings(image, corner, all);

    Sheet sheet{std::move(image)};
    while (int(sheet.size()) < zoomSteps) sheet.push_back(halfAsLarge(sheet.back()));
    return sheet;
}

MapPicture::Sheets MapPicture::drawSome(const std::vector<Square>& squares) {
    using Clock = std::chrono::steady_clock;
    const auto end = Clock::now() + std::chrono::milliseconds(50);
    Sheets done;
    for (Square square : squares) {
        done.emplace_back(square, draw(square));
        if (Clock::now() > end) break;
    }
    return done;
}

bool MapPicture::load(glm::vec2 low, glm::vec2 high) {
    bool isNew = false;
    if (drawing.valid()) {
        if (drawing.wait_for(std::chrono::seconds(0)) != std::future_status::ready) return false;
        for (auto& [square, sheet] : drawing.get()) {
            isNew |= !sheet.empty();
            sheets[square] = std::move(sheet);
        }
    }
    std::vector<Square> missing;
    const glm::vec2 edge(mapSize / 2 - 1);
    for (Square square : squaresBetween(glm::clamp(low, -edge, edge), glm::clamp(high, -edge, edge)))
        if (!sheets.contains(square)) missing.push_back(square);
    if (missing.empty()) return isNew;
    // From the middle of the window to its sides
    const glm::vec2 middle = (low + high) / 2.0f / squareSize - 0.5f;
    auto far = [&](Square square) { return glm::distance(glm::vec2(square.x, square.z), middle); };
    std::sort(missing.begin(), missing.end(), [&](Square a, Square b) { return far(a) < far(b); });
    drawing = std::async(std::launch::async, [this, squares = std::move(missing)] { return drawSome(squares); });
    return isNew;
}

Image MapPicture::cut(glm::ivec2 corner, glm::ivec2 size, int zoom) const {
    Image image(size.x, size.y);
    std::fill(image.pixels.begin(), image.pixels.end(), toPixel(fieldColor));
    const int side = sheetSide >> zoom;
    for (const auto& [square, sheet] : sheets) {
        if (sheet.empty()) continue;
        const glm::ivec2 start = glm::ivec2(square.x, square.z) * side - corner; // of the square, in the image
        const glm::ivec2 low = glm::max(start, 0), high = glm::min(start + side, size);
        if (low.x >= high.x) continue;
        for (int y = low.y; y < high.y; ++y) {
            const auto from = sheet[zoom].pixels.begin() + size_t(y - start.y) * side + (low.x - start.x);
            std::copy(from, from + (high.x - low.x), image.pixels.begin() + size_t(y) * size.x + low.x);
        }
    }
    return image;
}
