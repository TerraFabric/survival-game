#include "menu.h"
#include <algorithm>

static const int rowHeight = 12; // UI pixels

Rect Menu::whole(glm::ivec2 screen) const {
    int width = 60;
    for (const Line& line : lines) width = std::max(width, Ui::textWidth(line.label) + 12);
    glm::ivec2 size(width, int(lines.size()) * rowHeight + 2);
    return {glm::min(position, screen - size), size};
}

Rect Menu::line(int number, glm::ivec2 screen) const {
    Rect all = whole(screen);
    return {all.position + glm::ivec2(1, 1 + number * rowHeight), {all.size.x - 2, rowHeight}};
}

int Menu::lineAt(glm::ivec2 mouse, glm::ivec2 screen) const {
    for (int i = 0; i < int(lines.size()); ++i)
        if (line(i, screen).has(mouse)) return i;
    return -1;
}

void Menu::draw(Ui& ui, glm::ivec2 mouse, glm::ivec2 screen) const {
    drawFrame(ui, whole(screen));
    int pointed = lineAt(mouse, screen);
    for (int i = 0; i < int(lines.size()); ++i) {
        Rect place = line(i, screen);
        if (i == pointed) ui.box(place.position, place.size, markColor);
        ui.text(place.position + glm::ivec2(5, 3), lines[i].label, lines[i].possible ? bright : dim);
    }
    if (pointed >= 0 && !lines[pointed].tip.empty()) drawTooltip(ui, mouse, screen, lines[pointed].tip);
}
