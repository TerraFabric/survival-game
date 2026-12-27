#pragma once
#include "shared/items.h"
#include <glm/glm.hpp>

class Ui;

// Small pictures for the interface, 10 x 10 UI pixels. They are drawn with letters in icons.cpp.
// The items come first, in the same order as ItemId.
enum class Icon { Log, Plank, Nails, Food, Hammer, Axe, Jeans, Backpack, Hands, Crate, Ground, Weight };
const int iconSize = 10;
inline Icon iconOf(ItemId id) { return Icon(int(id)); }
static_assert(int(Icon::Hands) == int(ItemId::Count));

void drawIcon(Ui& ui, Icon icon, glm::ivec2 position, float solid = 1); // solid: 0 can't be seen
