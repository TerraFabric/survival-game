#pragma once
#include "saved_player.h"
#include "shared/squares.h"
#include <entt/entt.hpp>
#include <map>
#include <set>
#include <string>

// The world as the text of a file, and back. It is JSON, with the ids of things and not their numbers,
// so it still works when something is added to the data files. What no longer exists there is left out.

using People = std::map<std::string, SavedPlayer>; // everyone who ever joined, by ID
using SquareTexts = std::map<Square, std::string>; // what is in each square, without the players

// Exactly these squares. An empty one has an empty text. The others remember when it was, in days.
SquareTexts writeSquares(const entt::registry& registry, const std::set<Square>& squares, double days);
// Adds what is in the text. What happened there since it was written is made up for. Throws if the text is broken, with the line. An empty text is an empty square.
void readSquare(entt::registry& registry, Square square, const std::string& text, double days);
void clearSquares(entt::registry& registry, const std::set<Square>& squares); // everything but the players

// A saved world. Its squares stay text, because most of them are not needed now.
struct SavedWorld {
    double days = 0;
    People people;
    SquareTexts squares; // where someone has been. The others come from the map
};
std::string writeWorldFile(const SavedWorld& world);
SavedWorld readWorldFile(const std::string& text); // throws as well. Also reads the worlds from before there were squares
