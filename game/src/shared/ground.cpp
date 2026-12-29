#include "ground.h"
#include "components.h"
#include "data_file.h"
#include <algorithm>
#include <engine/scene/components.h>
#include <glm/gtc/noise.hpp>
#include <stdexcept>
#include <tuple>
#include <utility>

// --- The types

static std::vector<GroundType> types; // in the order of the file

static glm::vec3 readColor(Entry& entry, const Json& json) {
    if (json.kind != Json::List || json.values.size() != 3) entry.fail("a color is a list of 3 numbers from 0 to 1", json.line);
    glm::vec3 color;
    for (int i = 0; i < 3; ++i) {
        const Json& value = json.values[i];
        if (value.kind != Json::Number || value.number < 0 || value.number > 1) entry.fail("a color is a list of 3 numbers from 0 to 1", json.line);
        color[i] = float(value.number);
    }
    return color;
}

void loadGrounds() {
    types.clear();
    readDataFile("grounds.json", [](Entry& entry) {
        GroundType type{.id = entry.id, .name = entry.text("name")};
        for (const Json& color : entry.get("colors", Json::List).values) type.colors.push_back(readColor(entry, color));
        if (type.colors.empty()) entry.fail("it needs at least one color");
        if (entry.has("specks"))
            for (const Json& json : entry.get("specks", Json::List).values) {
                Entry speck = entry.element(json);
                type.specks.push_back({readColor(speck, speck.get("color", Json::List)), speck.count("oneIn")});
                speck.checkNames();
            }
        type.streaks = entry.count("streaks");
        type.grass = entry.yes("grass");
        type.high = entry.yes("high");
        type.soft = entry.yes("soft");
        types.push_back(std::move(type));
    });
    if (types.empty() || types.size() > 255) throw std::runtime_error("grounds.json needs 1 to 255 kinds of ground");
}

int groundTypeCount() { return int(types.size()); }
const GroundType& typeOf(GroundId id) { return types[int(id)]; }

GroundId findGround(const std::string& id) {
    for (int i = 0; i < groundTypeCount(); ++i)
        if (types[i].id == id) return GroundId(i);
    throw std::runtime_error("There is no ground \"" + id + "\" in grounds.json");
}

// --- The tiles

static glm::ivec2 firstTile(Square square) { return glm::ivec2(square.x, square.z) * PaintedGround::side; }
static glm::ivec2 tileAt(glm::vec3 position) { return glm::ivec2(glm::floor(glm::vec2(position.x, position.z) * float(PaintedGround::perUnit))); }

static entt::entity findGroundOf(const entt::registry& registry, Square square) { // or null
    for (auto [entity, ground, transform] : registry.view<const PaintedGround, const Transform>().each()) // not more than the loaded squares
        if (squareAt(transform.position) == square) return entity;
    return entt::null;
}

void addGround(entt::registry& registry, Square square, PaintedGround ground) {
    const entt::entity entity = registry.create();
    registry.emplace<Transform>(entity, squareSize * glm::vec3(square.x + 0.5f, 0, square.z + 0.5f));
    registry.emplace<PaintedGround>(entity, std::move(ground));
}

void addRoadLine(entt::registry& registry, glm::vec3 position, float angle, float length) {
    const entt::entity entity = registry.create();
    registry.emplace<Transform>(entity, position, glm::vec3(0, angle, 0));
    registry.emplace<RoadLine>(entity, length);
}

void paint(entt::registry& registry, const Brush& brush, glm::vec3 middle) {
    const glm::vec2 place(middle.x, middle.z);
    paintWhere(registry, brush.id, place - brush.radius, place + brush.radius, [&](glm::vec2 tile, GroundId) {
        const glm::vec2 away = glm::abs(tile - place);
        return (brush.round ? glm::length(away) : glm::max(away.x, away.y)) <= brush.radius;
    });
}

void paintWhere(entt::registry& registry, GroundId id, glm::vec2 low, glm::vec2 high, const std::function<bool(glm::vec2, GroundId)>& isInside) {
    std::vector<entt::entity> covered;
    for (auto [entity, line, transform] : registry.view<const RoadLine, const Transform>().each()) {
        const glm::vec2 place(transform.position.x, transform.position.z);
        if (glm::all(glm::greaterThanEqual(place, low)) && glm::all(glm::lessThanEqual(place, high)) && isInside(place, groundAt(registry, transform.position))) covered.push_back(entity);
    }
    registry.destroy(covered.begin(), covered.end());

    const LoadedSquares* loaded = registry.ctx().find<LoadedSquares>();
    const glm::ivec2 lowTile = tileAt({low.x, 0, low.y}), highTile = tileAt({high.x, 0, high.y});
    const Square first = squareAt({low.x, 0, low.y}), last = squareAt({high.x, 0, high.y});
    const int edge = int(mapSize / squareSize) / 2; // the first square outside of the map
    for (int z = std::max(first.z, -edge); z <= std::min(last.z, edge - 1); ++z)
        for (int x = std::max(first.x, -edge); x <= std::min(last.x, edge - 1); ++x) {
            const Square square{x, z};
            if (loaded && !loaded->list.contains(square)) continue;
            if (findGroundOf(registry, square) == entt::null) addGround(registry, square, {});
            PaintedGround& ground = registry.get<PaintedGround>(findGroundOf(registry, square));
            const glm::ivec2 start = firstTile(square);
            const glm::ivec2 from = glm::max(lowTile - start, 0), to = glm::min(highTile - start, PaintedGround::side - 1);
            for (int row = from.y; row <= to.y; ++row)
                for (int column = from.x; column <= to.x; ++column) {
                    GroundId& tile = ground.tiles[size_t(row) * PaintedGround::side + column];
                    if (isInside((glm::vec2(start + glm::ivec2(column, row)) + 0.5f) / float(PaintedGround::perUnit), tile)) tile = id;
                }
        }
}

// --- The look. Everything comes from the place in the world, so it never repeats, and the same place always looks the same.
// It is worked out for whole pixels: a unit has more of them to the side than to the back, because the camera looks at the ground at an angle.

static const glm::ivec2 pixelsPerUnit(18, 9);
static const int around = 2; // tiles. A frayed border needs to know what is next to it

static unsigned mix(int x, int y, unsigned salt) { // looks random, but is always the same for the same numbers
    unsigned value = unsigned(x) * 374761393u + unsigned(y) * 668265263u + salt * 2147483647u;
    value = (value ^ (value >> 13)) * 1274126177u;
    return value ^ (value >> 16);
}
static float part(unsigned value) { return float(value & 0xffff) / 65535; } // 0 to 1
static int divide(int value, int by) { return value >= 0 ? value / by : -((by - 1 - value) / by); } // rounds down, also below 0

// Which tile a pixel belongs to. With the borders frayed, it can be one next to it, but not further away.
static glm::ivec2 tileOf(glm::ivec2 pixel) { return {divide(pixel.x, pixelsPerUnit.x / PaintedGround::perUnit), divide(pixel.y * PaintedGround::perUnit, pixelsPerUnit.y)}; }
static glm::ivec2 frayed(glm::ivec2 pixel) {
    const glm::ivec2 cell(12, 6); // pixels. Between their corners, it changes slowly
    const glm::ivec2 at(divide(pixel.x, cell.x), divide(pixel.y, cell.y));
    const glm::vec2 inside = glm::vec2(pixel - at * cell) / glm::vec2(cell);
    const float back = glm::mix(part(mix(at.x, at.y, 1)), part(mix(at.x + 1, at.y, 1)), inside.x);
    const float front = glm::mix(part(mix(at.x, at.y + 1, 1)), part(mix(at.x + 1, at.y + 1, 1)), inside.x);
    const float stroke = part(mix(divide(pixel.x + int(mix(0, pixel.y, 2) % 9), 9), pixel.y, 3));
    return pixel + glm::ivec2((stroke - 0.5f) * 14, (glm::mix(back, front, inside.y) - 0.5f) * 8);
}

// Hard kinds have clean borders in all directions, and not the steps of the tiles: the kind with the most weight around the pixel wins.
template <typename TileKind> // a function that gives the kind of a tile
static GroundId kindOf(glm::ivec2 pixel, TileKind kindOfTile) {
    const glm::ivec2 tile = tileOf(pixel);
    const glm::vec2 inside = (glm::vec2(pixel) + 0.5f) * float(PaintedGround::perUnit) / glm::vec2(pixelsPerUnit) - glm::vec2(tile) - 0.5f; // -0.5 to 0.5, from its middle
    const glm::vec2 weights[] = {0.5f * (0.5f - inside) * (0.5f - inside), 0.75f - inside * inside, 0.5f * (0.5f + inside) * (0.5f + inside)};
    GroundId kinds[9];
    float each[9]{}, soft = 0, mostSoft = 0; // each: of the kind of that tile, collected at the first tile that has it
    GroundId softest{0};
    int hardest = -1;
    for (int i = 0; i < 9; ++i) {
        const glm::ivec2 step(i % 3, i / 3);
        kinds[i] = kindOfTile(tile + step - 1);
        const int same = int(std::find(kinds, kinds + i, kinds[i]) - kinds);
        each[same] += weights[step.x].x * weights[step.y].y;
        if (typeOf(kinds[i]).soft) soft += weights[step.x].x * weights[step.y].y;
    }
    for (int i = 0; i < 9; ++i) {
        const bool isSoft = typeOf(kinds[i]).soft;
        if (isSoft && each[i] > mostSoft) {
            mostSoft = each[i];
            softest = kinds[i];
        }
        if (!isSoft && each[i] > 0 && (hardest < 0 || each[i] > each[hardest])) hardest = i;
    }
    if (hardest >= 0 && each[hardest] >= soft) return kinds[hardest];
    if (const GroundId other = kindOfTile(tileOf(frayed(pixel))); typeOf(other).soft) return other;
    return typeOf(kinds[4]).soft ? kinds[4] : softest;
}

static float brightness(glm::ivec2 pixel) { // changes slowly from place to place
    const glm::vec2 place = glm::vec2(pixel) / glm::vec2(pixelsPerUnit);
    return glm::perlin(place * glm::vec2(0.13f, 0.21f)) + 0.5f * glm::perlin(place * glm::vec2(0.4f, 0.7f) + 50.0f);
}

static glm::vec3 colorOf(GroundId id, glm::ivec2 pixel, float bright) {
    const GroundType& type = typeOf(id);
    for (size_t i = 0; i < type.specks.size(); ++i)
        if (mix(pixel.x, pixel.y, 10 + unsigned(i)) % unsigned(type.specks[i].oneIn) == 0) return type.specks[i].color;
    const int start = int(mix(0, pixel.y, 4) % unsigned(type.streaks)); // each row of strokes begins somewhere else
    const float stroke = part(mix(divide(pixel.x + start, type.streaks), pixel.y, 5)) - 0.5f;
    const float light = glm::clamp(0.5f + 0.55f * bright + 0.55f * stroke, 0.0f, 0.999f);
    return type.colors[size_t(light * float(type.colors.size()))];
}

// Only for a few pixels: for each one, it looks for the square again.
static auto tilesOf(const entt::registry& registry) {
    return [&registry](glm::ivec2 tile) {
        const Square square{divide(tile.x, PaintedGround::side), divide(tile.y, PaintedGround::side)};
        const entt::entity entity = findGroundOf(registry, square);
        const glm::ivec2 inside = tile - firstTile(square);
        return entity != entt::null ? registry.get<PaintedGround>(entity).tiles[size_t(inside.y) * PaintedGround::side + inside.x] : GroundId(0);
    };
}

static glm::ivec2 pixelAt(glm::vec3 position) { return glm::ivec2(glm::floor(glm::vec2(position.x, position.z) * glm::vec2(pixelsPerUnit))); }

GroundId groundAt(const entt::registry& registry, glm::vec3 position) { return kindOf(pixelAt(position), tilesOf(registry)); }

glm::vec3 groundColor(const entt::registry& registry, glm::vec3 position) {
    const glm::ivec2 pixel = pixelAt(position);
    return colorOf(groundAt(registry, position), pixel, brightness(pixel));
}

std::vector<GroundId> tilesFrom(const entt::registry& registry, glm::ivec2 first, int side) {
    std::vector<GroundId> tiles(size_t(side) * side);
    for (auto [entity, ground, transform] : registry.view<const PaintedGround, const Transform>().each()) {
        const glm::ivec2 start = firstTile(squareAt(transform.position)); // of the square
        const glm::ivec2 low = glm::max(first, start), high = glm::min(first + side, start + PaintedGround::side);
        if (low.x >= high.x) continue;
        for (int z = low.y; z < high.y; ++z) {
            const auto from = ground.tiles.begin() + size_t(z - start.y) * PaintedGround::side + (low.x - start.x);
            std::copy(from, from + (high.x - low.x), tiles.begin() + size_t(z - first.y) * side + (low.x - first.x));
        }
    }
    return tiles;
}

std::vector<GroundId> tilesAround(const entt::registry& registry, glm::ivec2 corner, int size) {
    return tilesFrom(registry, corner * PaintedGround::perUnit - around, size * PaintedGround::perUnit + 2 * around);
}

std::vector<glm::vec4> linesAround(const entt::registry& registry, glm::ivec2 corner, int size) {
    std::vector<glm::vec4> lines;
    for (auto [entity, line, transform] : registry.view<const RoadLine, const Transform>().each()) {
        const glm::vec2 middle(transform.position.x, transform.position.z);
        const glm::vec2 half = line.length / 2 * glm::vec2(glm::cos(transform.angles.y), -glm::sin(transform.angles.y));
        const glm::vec2 low = glm::min(middle - half, middle + half), high = glm::max(middle - half, middle + half), first(corner);
        if (glm::all(glm::greaterThan(high + 1.0f, first)) && glm::all(glm::lessThan(low - 1.0f, first + float(size)))) lines.push_back({middle - half, middle + half});
    }
    std::sort(lines.begin(), lines.end(), [](glm::vec4 a, glm::vec4 b) { return std::tie(a.x, a.y, a.z, a.w) < std::tie(b.x, b.y, b.z, b.w); });
    return lines;
}

// Worn off here and there, and only on hard ground.
static void drawLine(GroundPiece& piece, glm::vec4 line, glm::ivec2 start) {
    const glm::vec3 white(0.78f, 0.77f, 0.72f);
    const float half = 0.11f; // units, to each side
    const glm::vec2 from(line.x, line.y), along = glm::vec2(line.z, line.w) - from, scale(pixelsPerUnit);
    const float length = glm::max(glm::length(along), 0.01f);
    const glm::ivec2 size(piece.image.width, piece.image.height);
    const glm::ivec2 low = glm::max(glm::ivec2(glm::floor((glm::min(from, from + along) - half) * scale)) - start, 0);
    const glm::ivec2 high = glm::min(glm::ivec2(glm::ceil((glm::max(from, from + along) + half) * scale)) - start, size - 1);
    for (int y = low.y; y <= high.y; ++y)
        for (int x = low.x; x <= high.x; ++x) {
            const glm::ivec2 pixel = start + glm::ivec2(x, y);
            const glm::vec2 way = (glm::vec2(pixel) + 0.5f) / scale - from;
            const float far = glm::dot(way, along) / length, side = (way.x * along.y - way.y * along.x) / length;
            const size_t place = size_t(y) * size.x + x;
            if (far < 0 || far > length || glm::abs(side) > half || typeOf(piece.kinds[place]).soft || mix(pixel.x, pixel.y, 30) % 9 == 0) continue;
            piece.image.pixels[place] = glm::u8vec4(white * (0.9f + 0.1f * part(mix(pixel.x, pixel.y, 31))) * 255.0f, 255);
        }
}

GroundPiece makePiece(const std::vector<GroundId>& tiles, const std::vector<glm::vec4>& lines, glm::ivec2 corner, int size) {
    const int side = size * PaintedGround::perUnit + 2 * around, step = 4; // pixels. The brightness is only worked out for every fourth one, to be faster
    const glm::ivec2 first = corner * PaintedGround::perUnit - around, start = corner * pixelsPerUnit;
    auto kindOfTile = [&](glm::ivec2 tile) { return tiles[size_t(tile.y - first.y) * side + (tile.x - first.x)]; };
    std::vector<bool> isBorder(tiles.size()); // something else is next to it. All others are quick
    for (int z = 1; z + 1 < side; ++z)
        for (int x = 1; x + 1 < side; ++x)
            for (int i = 0; i < 9; ++i)
                if (tiles[size_t(z + i / 3 - 1) * side + x + i % 3 - 1] != tiles[size_t(z) * side + x]) isBorder[size_t(z) * side + x] = true;

    GroundPiece piece{Image(size * pixelsPerUnit.x, size * pixelsPerUnit.y)};
    piece.kinds.resize(piece.image.pixels.size());
    std::vector<float> bright(size_t(piece.image.width / step + 1));
    for (int y = 0; y < piece.image.height; ++y) {
        if (y % step == 0)
            for (size_t i = 0; i < bright.size(); ++i) bright[i] = brightness(start + glm::ivec2(int(i) * step, y));
        for (int x = 0; x < piece.image.width; ++x) {
            const glm::ivec2 pixel = start + glm::ivec2(x, y), tile = tileOf(pixel);
            const size_t place = size_t(y) * piece.image.width + x;
            const GroundId kind = isBorder[size_t(tile.y - first.y) * side + (tile.x - first.x)] ? kindOf(pixel, kindOfTile) : kindOfTile(tile);
            piece.kinds[place] = kind;
            piece.image.pixels[place] = glm::u8vec4(colorOf(kind, pixel, bright[x / step]) * 255.0f + 0.5f, 255);
        }
    }
    for (glm::vec4 line : lines) drawLine(piece, line, start);
    return piece;
}
