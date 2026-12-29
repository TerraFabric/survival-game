#pragma once
#include "saved_world.h"
#include "shared/squares.h"
#include <entt/entt.hpp>

// Which squares of the world are in the registry. The others are text, and what nobody has been to yet comes from the map.
// The time is in days, as in Server. What nobody was near still grows and burns: it happens when the square is loaded again.
class WorldSquares {
public:
    // Fills the registry. Away: the squares of a saved world. Whatever isn't in there comes from the map.
    explicit WorldSquares(entt::registry& registry, SquareTexts away = {});

    // These throw if a file of the map is broken.
    void loadAround(glm::vec3 position, double days);
    void keepOnly(const std::set<Square>& wanted, double days); // loads the ones that are missing, and puts away the others

    bool isLoaded(Square square) const { return loaded().contains(square); }
    SquareTexts allTexts(double days) const; // of every square that was ever loaded
    std::string textOf(Square square, double days) const;
    void replace(Square square, const std::string& text, double days); // all that is in it

private:
    const std::set<Square>& loaded() const { return registry.ctx().get<LoadedSquares>().list; }
    void load(Square square, double days);

    entt::registry& registry;
    SquareTexts away;
};
