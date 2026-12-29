#include "map_picture.h"
#include "client/ui/style.h"
#include "server/map.h"
#include "server/saved_world.h"
#include "shared/building.h"
#include "shared/ground.h"
#include "shared/trees.h"
#include <algorithm>
#include <chrono>
#include <engine/scene/components.h>
#include <exception>
#include <iterator>

static const int sheetSide = PaintedGround::side; // pixels at the closest zoom: one for each tile of the ground
static const float pixelsPerUnit = PaintedGround::perUnit;

static glm::u8vec4 toPixel(glm::vec3 color) { return glm::u8vec4(color * 255.0f + 0.5f, 255); }
static void tint(glm::u8vec4& pixel, glm::vec3 color, float part) { pixel = toPixel(glm::mix(glm::vec3(pixel) / 255.0f, color, part)); }

void MapPicture::fill(Image& image, glm::vec2 corner, const Mark& mark) {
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
            if (mark.round ? glm::length(away) <= 1 : glm::max(away.x, away.y) <= 1) tint(image.pixels[size_t(y) * sheetSide + x], mark.color, mark.part);
        }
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
    const glm::vec3 paper(paperColor);
    Things things;
    for (auto [entity, ground] : registry.view<const PaintedGround>().each()) things.ground = ground.tiles;

    auto mark = [&](int layer, const Transform& transform, glm::vec2 half, bool round, glm::vec3 color, float part) {
        things.layers[layer].push_back({{transform.position.x, transform.position.z}, half, transform.angles.y, round, color, part});
    };
    for (auto [entity, tree, transform] : registry.view<const Tree, const Transform>().each())
        mark(0, transform, glm::vec2(1.7f), true, typeOf(tree.id).leafColor.value_or(glm::vec3(softInk)), 0.4f);
    for (auto [entity, building, transform] : registry.view<const Building, const Transform>().each()) {
        if (transform.position.y > 0.5f) continue; // only the ground floor
        const BuildingType& type = typeOf(building.id);
        if (type.floor) mark(1, transform, type.collider.halfSize, false, glm::mix(paper, glm::vec3(redInk), 0.45f), 1);
        else if (type.holdsUp) mark(3, transform, type.collider.halfSize, false, ink, 1);
        else if (type.vaultable) mark(2, transform, type.collider.halfSize, false, softInk, 0.7f);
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

MapPicture::Sheet MapPicture::draw(Square square) {
    const glm::vec2 corner = glm::vec2(square.x, square.z) * squareSize;
    const glm::vec3 paper(paperColor);
    const Things& ours = thingsOf(square);
    bool isEmpty = ours.ground.empty();
    std::vector<const Things*> all; // also of the squares around it
    for (Square other : squaresAround(square)) {
        all.push_back(&thingsOf(other)); // a std::map never moves what is in it
        for (const std::vector<Mark>& layer : all.back()->layers) isEmpty &= layer.empty();
    }
    if (isEmpty) return {};

    Image image(sheetSide, sheetSide);
    std::fill(image.pixels.begin(), image.pixels.end(), toPixel(paper));
    for (size_t i = 0; i < ours.ground.size(); ++i)
        if (const GroundId id = ours.ground[i]; id != GroundId(0)) { // the first kind is everywhere, so it stays paper
            const std::vector<glm::vec3>& colors = typeOf(id).colors;
            image.pixels[i] = toPixel(glm::mix(paper, colors[colors.size() / 2], 0.6f));
        }
    for (size_t layer = 0; layer < std::size(ours.layers); ++layer)
        for (const Things* some : all)
            for (const Mark& mark : some->layers[layer]) fill(image, corner, mark);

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
    std::fill(image.pixels.begin(), image.pixels.end(), toPixel(glm::vec3(paperColor)));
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
