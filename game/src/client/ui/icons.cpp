#include "icons.h"
#include "style.h"

void drawSprite(Ui& ui, const std::string& name, glm::ivec2 position, float solid) {
    if (hasPicture(name)) drawPicture(ui, name, position, {1, 1, 1, solid});
    else drawText(ui, Font::Hand, position + glm::ivec2(5, -2), "?", {redInk.r, redInk.g, redInk.b, solid});
}

void drawIcon(Ui& ui, Icon icon, glm::ivec2 position, float solid, bool big) {
    static const char* const names[] = {"backpack", "skills", "craft", "build", "hammer", "hands", "crate", "ground", "weight", "health", "map"}; // in the order of Icon
    drawPicture(ui, std::string("icon_") + names[int(icon)] + (big ? "" : "_small"), position, {1, 1, 1, solid});
}

void drawIcon(Ui& ui, ItemId item, glm::ivec2 position, float solid) { drawSprite(ui, typeOf(item).sprite, position, solid); }
