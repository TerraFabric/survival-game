#include "squares.h"
#include <algorithm>
#include <cstdlib>

Square squareAt(glm::vec3 position) { return {int(glm::floor(position.x / squareSize)), int(glm::floor(position.z / squareSize))}; }

int farBetween(Square a, Square b) { return std::max(std::abs(a.x - b.x), std::abs(a.z - b.z)); }

std::set<Square> squaresAround(Square middle) {
    std::set<Square> squares;
    for (int z = -1; z <= 1; ++z)
        for (int x = -1; x <= 1; ++x) squares.insert({middle.x + x, middle.z + z});
    return squares;
}

std::set<Square> squaresBetween(glm::vec2 low, glm::vec2 high) {
    std::set<Square> squares;
    const Square first = squareAt({low.x, 0, low.y}), last = squareAt({high.x, 0, high.y});
    for (int z = first.z; z <= last.z; ++z)
        for (int x = first.x; x <= last.x; ++x) squares.insert({x, z});
    return squares;
}

bool isAllLoadedAround(const entt::registry& registry, glm::vec3 position) {
    const float around = 8; // units. More than the largest building, and than a zombie walks in a tick
    const LoadedSquares* loaded = registry.ctx().find<LoadedSquares>();
    if (!loaded) return true;
    for (float x : {-around, around})
        for (float z : {-around, around})
            if (!loaded->list.contains(squareAt(position + glm::vec3(x, 0, z)))) return false;
    return true;
}
