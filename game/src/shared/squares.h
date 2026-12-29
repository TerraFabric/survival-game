#pragma once
#include <compare>
#include <entt/entt.hpp>
#include <glm/glm.hpp>
#include <set>

// The map is far too large to have all of it in memory, so it is split into squares. Only the ones around the players are there.
// A thing belongs to the square that its position is in.

constexpr float squareSize = 64; // units. The furthest that a screen shows has to be less than this

struct Square {
    int x, z;
    auto operator<=>(const Square&) const = default;
};

Square squareAt(glm::vec3 position);
int farBetween(Square a, Square b); // in squares. 1 for all 8 around one
std::set<Square> squaresAround(Square middle); // with itself, so 9
std::set<Square> squaresBetween(glm::vec2 low, glm::vec2 high); // two corners, in x and z

// In the context of a registry that only has a part of the world: which part.
struct LoadedSquares {
    std::set<Square> list;
};
// Is everything around this place there? If not, what lies there may be on a floor that isn't loaded, so leave it alone.
bool isAllLoadedAround(const entt::registry& registry, glm::vec3 position);
