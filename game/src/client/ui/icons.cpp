#include "icons.h"
#include "art.h"

// Every letter is a color, and a dot is nothing.
static glm::vec3 colorOf(char letter) {
    switch (letter) {
    case 'k': return {0.13f, 0.12f, 0.13f}; // black
    case 'b': return {0.42f, 0.29f, 0.20f}; // bark
    case 'B': return {0.30f, 0.20f, 0.15f};
    case 'w': return {0.78f, 0.60f, 0.38f}; // wood
    case 'W': return {0.60f, 0.44f, 0.28f};
    case 'g': return {0.72f, 0.74f, 0.78f}; // metal
    case 'G': return {0.46f, 0.48f, 0.54f};
    case 'r': return {0.78f, 0.30f, 0.24f}; // red
    case 'R': return {0.55f, 0.20f, 0.18f};
    case 'j': return {0.34f, 0.47f, 0.70f}; // jeans
    case 'J': return {0.23f, 0.33f, 0.53f};
    case 'o': return {0.50f, 0.57f, 0.36f}; // olive
    case 'O': return {0.34f, 0.40f, 0.25f};
    case 's': return {0.85f, 0.62f, 0.46f}; // skin
    case 'S': return {0.65f, 0.44f, 0.32f};
    case 'e': return {0.45f, 0.62f, 0.30f}; // grass
    case 'E': return {0.32f, 0.47f, 0.24f};
    default: return {0.92f, 0.90f, 0.84f};  // white
    }
}

void drawLetters(Ui& ui, const std::vector<std::string>& icon, glm::ivec2 position, int size, float solid) {
    for (int y = 0; y < int(icon.size()); ++y) {
        const std::string& row = icon[y];
        for (int x = 0; x < int(row.size());) { // pixels of the same color in a row become one box
            int end = x;
            while (end < int(row.size()) && row[end] == row[x]) ++end;
            if (row[x] != '.' && row[x] != ' ') ui.box(position + glm::ivec2(x, y) * size, glm::ivec2(end - x, 1) * size, glm::vec4(colorOf(row[x]), solid));
            x = end;
        }
    }
}

void drawIcon(Ui& ui, Icon icon, glm::ivec2 position, float solid, bool big) {
    static const char* const names[] = {"backpack", "skills", "craft", "build", "hammer", "hands", "crate", "ground", "weight"}; // in the order of Icon
    drawPicture(ui, std::string("icon_") + names[int(icon)] + (big ? "" : "_small"), position, {1, 1, 1, solid});
}

void drawIcon(Ui& ui, ItemId item, glm::ivec2 position, float solid) {
    const ItemType& type = typeOf(item);
    if (hasPicture("item_" + type.id)) return drawPicture(ui, "item_" + type.id, position, {1, 1, 1, solid});

    // Nobody painted it yet, so the letters of its entry have to do.
    drawLetters(ui, type.icon, position + (iconSize - int(type.icon.size())) / 2, 1, solid);
}
