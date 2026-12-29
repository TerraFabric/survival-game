#pragma once
#include "shared/items.h"
#include <glm/glm.hpp>

class Ui;

// Small pictures for the interface, from the art: "icon_<name>" for these, and for an item the "sprite" of its entry in items.json.
enum class Icon { Backpack, Skills, Craft, Build, Hammer, Hands, Crate, Ground, Weight, Health, Map };
const int iconSize = 16, bigIconSize = 24; // UI pixels

void drawIcon(Ui& ui, Icon icon, glm::ivec2 position, float solid = 1, bool big = false); // solid: 0 can't be seen
void drawIcon(Ui& ui, ItemId item, glm::ivec2 position, float solid = 1);
void drawSprite(Ui& ui, const std::string& name, glm::ivec2 position, float solid = 1); // one that a data file names. A question mark if there is no such picture
