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

static const int sheetSide = PaintedGround::side; // pixels: one for each tile of the ground
static const float pixelsPerUnit = PaintedGround::perUnit;

static const glm::vec3 fieldColor(0.86f, 0.84f, 0.75f), forestColor(0.74f, 0.77f, 0.64f);
static const float amongTrees = 9; // units
static const int treesOfForest = 7; // so many that close make a place a forest. A few trees in a garden are not on the map

static glm::u8vec4 toPixel(glm::vec3 color) { return glm::u8vec4(color * 255.0f + 0.5f, 255); }

// Adds one for each pixel that is close to this tree.
static void countTree(std::vector<int>& near, glm::vec2 tree) {
    const glm::ivec2 low = glm::max(glm::ivec2(glm::floor((tree - amongTrees) * pixelsPerUnit)), 0);
    const glm::ivec2 high = glm::min(glm::ivec2(glm::ceil((tree + amongTrees) * pixelsPerUnit)), sheetSide - 1);
    for (int y = low.y; y <= high.y; ++y)
        for (int x = low.x; x <= high.x; ++x)
            if (glm::distance((glm::vec2(x, y) + 0.5f) / pixelsPerUnit, tree) < amongTrees) ++near[size_t(y) * sheetSide + x];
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
        if (type.floor && transform.position.y < 0.5f) things.floors.push_back(place);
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
void MapPicture::drawBuildings(Image& image, Square square, const std::vector<const Things*>& all) {
    using Place = std::pair<int, int>; // x and z
    auto key = [](glm::vec2 place) { return Place(int(glm::round(place.x)), int(glm::round(place.y))); };
    std::set<Place> left; // the floors that belong to no building yet
    std::multimap<Place, const Sign*> signs;
    for (const Things* things : all) {
        for (glm::vec2 floor : things->floors) left.insert(key(floor));
        for (const Sign& sign : things->signs) signs.emplace(key(sign.place), &sign);
    }
    while (!left.empty()) {
        std::vector<Place> floors{*left.begin()};
        left.erase(left.begin());
        std::set<std::string> things;
        for (size_t i = 0; i < floors.size(); ++i) { // it grows meanwhile
            const auto [x, z] = floors[i];
            for (int side = -1; side <= 1; ++side)
                for (int front = -1; front <= 1; ++front) {
                    const auto [first, last] = signs.equal_range({x + side, z + front});
                    for (auto sign = first; sign != last; ++sign) things.insert(sign->second->id);
                }
            for (const Place next : {Place(x - 2, z), Place(x + 2, z), Place(x, z - 2), Place(x, z + 2)})
                if (left.erase(next)) floors.push_back(next);
        }
        const glm::u8vec4 color = toPixel(mapBuildingWith(things).color);
        for (const auto& [x, z] : floors) {
            // A building can go on in the next square, which draws that part.
            const glm::ivec2 middle = (glm::ivec2(x, z) - glm::ivec2(square.x, square.z) * int(squareSize)) * PaintedGround::perUnit;
            const glm::ivec2 low = glm::max(middle - PaintedGround::perUnit, 0), high = glm::min(middle + PaintedGround::perUnit, sheetSide);
            for (int row = low.y; row < high.y; ++row)
                for (int column = low.x; column < high.x; ++column) image.pixels[size_t(row) * sheetSide + column] = color;
        }
    }
}

MapPicture::Drawn MapPicture::make(Square square) {
    const glm::vec2 corner = glm::vec2(square.x, square.z) * squareSize;
    const Things& ours = thingsOf(square);
    std::vector<const Things*> all; // also of the squares around it
    size_t trees = 0, floors = 0;
    for (Square other : squaresAround(square)) {
        all.push_back(&thingsOf(other)); // a std::map never moves what is in it
        trees += all.back()->trees.size();
        floors += all.back()->floors.size();
    }
    if (ours.ground.empty() && floors == 0 && trees == 0) return {square};

    Drawn drawn{square, Image(sheetSide, sheetSide)};
    std::vector<glm::u8vec4>& pixels = drawn.ground.pixels;
    std::fill(pixels.begin(), pixels.end(), toPixel(fieldColor));
    std::vector<int> near(pixels.size()); // trees, for each pixel
    for (const Things* some : all)
        for (glm::vec2 tree : some->trees) countTree(near, tree - corner);
    for (size_t i = 0; i < near.size(); ++i)
        if (near[i] >= treesOfForest) pixels[i] = toPixel(forestColor);
    for (size_t i = 0; i < ours.ground.size(); ++i)
        if (const std::optional<glm::vec3>& color = typeOf(ours.ground[i]).mapColor) pixels[i] = toPixel(*color);
    drawBuildings(drawn.ground, square, all);
    return drawn;
}

std::vector<MapPicture::Drawn> MapPicture::makeSome(const std::vector<Square>& squares) {
    using Clock = std::chrono::steady_clock;
    const auto end = Clock::now() + std::chrono::milliseconds(50);
    std::vector<Drawn> done;
    for (Square square : squares) {
        done.push_back(make(square));
        if (Clock::now() > end) break;
    }
    return done;
}

static std::vector<Vertex> flatSquare() {
    std::vector<Vertex> vertices;
    for (glm::vec2 corner : {glm::vec2(0, 0), glm::vec2(0, 1), glm::vec2(1, 1), glm::vec2(0, 0), glm::vec2(1, 1), glm::vec2(1, 0)}) {
        Vertex vertex{squareSize * glm::vec3(corner.x, 0, corner.y), {0, 1, 0}, glm::vec3(1)};
        vertex.uv = corner;
        vertices.push_back(vertex);
    }
    return vertices;
}
MapPicture::MapPicture() : flat(flatSquare()) {}

void MapPicture::load(const DioramaView& view, const std::set<Square>& wanted) {
    if (drawing.valid()) {
        if (drawing.wait_for(std::chrono::seconds(0)) != std::future_status::ready) return;
        for (const Drawn& drawn : drawing.get()) {
            std::unique_ptr<Texture>& sheet = sheets[drawn.square];
            if (drawn.ground.width > 0) sheet = std::make_unique<Texture>(drawn.ground, true);
        }
    }
    std::vector<Square> missing;
    for (Square square : wanted)
        if (!sheets.contains(square)) missing.push_back(square);
    if (missing.empty()) return;
    // From the middle of the window to its sides
    const glm::vec2 middle = glm::vec2(view.target.x, view.target.z) / squareSize - 0.5f;
    auto far = [&](Square square) { return glm::distance(glm::vec2(square.x, square.z), middle); };
    std::sort(missing.begin(), missing.end(), [&](Square a, Square b) { return far(a) < far(b); });
    drawing = std::async(std::launch::async, [this, squares = std::move(missing)] { return makeSome(squares); });
}

const Texture& MapPicture::draw(const DioramaView& view) {
    glm::vec2 low(mapSize), high(-mapSize); // of the ground that is on the picture
    for (glm::ivec2 corner : {glm::ivec2(0, 0), glm::ivec2(1, 0), glm::ivec2(0, 1), glm::ivec2(1, 1)}) {
        const glm::vec3 place = view.groundAt(corner * view.size);
        low = glm::min(low, glm::vec2(place.x, place.z));
        high = glm::max(high, glm::vec2(place.x, place.z));
    }
    const glm::vec2 edge(mapSize / 2 - 1);
    const std::set<Square> wanted = squaresBetween(glm::clamp(low, -edge, edge), glm::clamp(high, -edge, edge));
    load(view, wanted);

    diorama.begin(view, fieldColor);
    for (Square square : wanted) {
        const auto sheet = sheets.find(square);
        if (sheet != sheets.end() && sheet->second) diorama.draw(flat, squareSize * glm::vec3(square.x, 0, square.z), sheet->second.get());
    }
    return diorama.end();
}
