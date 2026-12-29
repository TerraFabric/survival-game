#include "world_squares.h"
#include "map.h"
#include <algorithm>
#include <engine/physics/near.h>
#include <exception>
#include <iterator>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

WorldSquares::WorldSquares(entt::registry& registry, SquareTexts away) : registry(registry), away(std::move(away)) {
    registry.ctx().emplace<LoadedSquares>();
    sortByPlace(registry);
}

void WorldSquares::load(Square square, double days) {
    if (isLoaded(square)) return;
    const auto found = away.find(square);
    try {
        readSquare(registry, square, found != away.end() ? found->second : mapSquare(square), days);
    } catch (const std::exception& error) {
        clearSquares(registry, {square}); // what came before the mistake
        throw std::runtime_error("Square " + std::to_string(square.x) + "_" + std::to_string(square.z) + (found != away.end() ? " of the world: " : " of the map: ") + error.what());
    }
    registry.ctx().get<LoadedSquares>().list.insert(square); // last, because reading can throw
}

void WorldSquares::loadAround(glm::vec3 position, double days) {
    for (Square square : squaresAround(squareAt(position))) load(square, days);
}

void WorldSquares::keepOnly(const std::set<Square>& wanted, double days) {
    std::set<Square> leaving;
    std::set_difference(loaded().begin(), loaded().end(), wanted.begin(), wanted.end(), std::inserter(leaving, leaving.end()));
    if (!leaving.empty()) {
        for (auto& [square, text] : writeSquares(registry, leaving, days)) away[square] = std::move(text);
        clearSquares(registry, leaving);
        for (Square square : leaving) registry.ctx().get<LoadedSquares>().list.erase(square);
    }
    for (Square square : wanted) load(square, days);
}

SquareTexts WorldSquares::allTexts(double days) const {
    SquareTexts all = writeSquares(registry, loaded(), days);
    all.insert(away.begin(), away.end()); // only the ones that aren't loaded: the texts of the others are old
    return all;
}

std::string WorldSquares::textOf(Square square, double days) const {
    if (isLoaded(square)) return writeSquares(registry, {square}, days).at(square);
    const auto found = away.find(square);
    return found != away.end() ? found->second : mapSquare(square);
}

void WorldSquares::replace(Square square, const std::string& text, double days) {
    away[square] = text;
    if (!isLoaded(square)) return;
    clearSquares(registry, {square});
    registry.ctx().get<LoadedSquares>().list.erase(square);
    load(square, days);
}
