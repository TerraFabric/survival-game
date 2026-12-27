#pragma once
#include "shared/items.h"
#include <glm/glm.hpp>

class Ui;

// Small pictures for the interface, from the art: "icon_<name>" for these, and "item_<id>" for an item.
// An item without one gets the picture of letters that is in its entry in assets/data/items.json.
enum class Icon { Backpack, Skills, Craft, Build, Hammer, Hands, Crate, Ground, Weight };
const int iconSize = 16, bigIconSize = 24; // UI pixels

void drawIcon(Ui& ui, Icon icon, glm::ivec2 position, float solid = 1, bool big = false); // solid: 0 can't be seen
void drawIcon(Ui& ui, ItemId item, glm::ivec2 position, float solid = 1);
void drawLetters(Ui& ui, const std::vector<std::string>& icon, glm::ivec2 position, int size, float solid = 1); // each letter is a square of this size
