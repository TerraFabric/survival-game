#pragma once
#include "shared/items.h"
#include <glm/glm.hpp>

class Ui;

// Small pictures for the interface, 10 x 10 UI pixels. They are drawn with letters:
// these in icons.cpp, and those of the items in assets/data/items.json.
enum class Icon { Backpack, Skills, Craft, Build, Hammer, Hands, Crate, Ground, Weight };
const int iconSize = 10;

void drawIcon(Ui& ui, Icon icon, glm::ivec2 position, float solid = 1, int scale = 1); // solid: 0 can't be seen
void drawIcon(Ui& ui, ItemId item, glm::ivec2 position, float solid = 1);
