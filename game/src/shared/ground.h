#pragma once
#include "squares.h"
#include <engine/renderer/image.h>
#include <entt/entt.hpp>
#include <functional>
#include <glm/glm.hpp>
#include <optional>
#include <string>
#include <vector>

// What the ground is made of, in tiles of half a unit. The kinds come from assets/data/grounds.json.
// The first one in the file is everywhere where nothing else was painted.

struct GroundType {
    struct Speck {
        glm::vec3 color;
        int oneIn; // of so many pixels
    };
    std::string id, name;
    std::vector<glm::vec3> colors; // from dark to light. The ones in the middle are used the most
    std::vector<Speck> specks;     // single pixels
    std::optional<glm::vec3> mapColor; // on the map on paper, if it is on it
    int streaks;                   // how long a stroke of one color is, in pixels
    bool grass;                    // blades grow on it
    bool high;                     // and in some places high grass
    bool soft;                     // a frayed border with other soft ones, and not a clean one like a road
};

// The place of a type in the list.
enum class GroundId : unsigned char {};

void loadGrounds(); // throws if there is a mistake in the file
int groundTypeCount();
const GroundType& typeOf(GroundId id);
GroundId findGround(const std::string& id); // throws if there is no such type

// A component: the ground of one square, on an entity in the middle of it. A square without one was never painted.
struct PaintedGround {
    static constexpr int perUnit = 2, side = int(squareSize) * perUnit; // tiles
    std::vector<GroundId> tiles = std::vector<GroundId>(side * side);   // row by row, from the lowest x and z
};

// A component: a white stroke on the road. Its Transform is in the middle of it, and it goes along x when it isn't turned.
struct RoadLine {
    float length; // units
};

struct Brush {
    GroundId id;
    float radius; // units. For a square one, half of its side
    bool round;
};
void addGround(entt::registry& registry, Square square, PaintedGround ground);
void addRoadLine(entt::registry& registry, glm::vec3 position, float angle, float length);
// Only where the world is loaded. The lines below the paint are gone.
void paint(entt::registry& registry, const Brush& brush, glm::vec3 middle);
// Any shape: it asks for each tile between two corners if it is in it, with its place in x and z and what is there now.
void paintWhere(entt::registry& registry, GroundId id, glm::vec2 low, glm::vec2 high, const std::function<bool(glm::vec2, GroundId)>& isInside);

// The tiles as they were painted, row by row, for a square piece from this tile on. The borders look a bit different, so see groundAt.
std::vector<GroundId> tilesFrom(const entt::registry& registry, glm::ivec2 first, int side);
GroundId groundAt(const entt::registry& registry, glm::vec3 position);
glm::vec3 groundColor(const entt::registry& registry, glm::vec3 position);

// To draw a square piece of it. The corner has the lowest x and z, and both are in units.
struct GroundPiece {
    Image image;
    std::vector<GroundId> kinds; // of each pixel
};
// All that this piece depends on
std::vector<GroundId> tilesAround(const entt::registry& registry, glm::ivec2 corner, int size);
std::vector<glm::vec4> linesAround(const entt::registry& registry, glm::ivec2 corner, int size); // each from x and z to x and z
GroundPiece makePiece(const std::vector<GroundId>& tiles, const std::vector<glm::vec4>& lines, glm::ivec2 corner, int size);
