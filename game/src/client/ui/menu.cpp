#include "menu.h"
#include <algorithm>

static const int rowHeight = 12; // UI pixels

static glm::ivec2 sizeOf(const std::vector<Menu::Line>& lines) {
    int width = 60;
    for (const Menu::Line& line : lines) width = std::max(width, Ui::textWidth(line.label) + (line.more.empty() ? 12 : 22));
    return {width, int(lines.size()) * rowHeight + 2};
}

static Rect rowOf(Rect frame, int number) {
    return {frame.position + glm::ivec2(1, 1 + number * rowHeight), {frame.size.x - 2, rowHeight}};
}

static int lineAt(const std::vector<Menu::Line>& lines, Rect frame, glm::ivec2 mouse) {
    for (int i = 0; i < int(lines.size()); ++i)
        if (rowOf(frame, i).has(mouse)) return i;
    return -1;
}

Rect Menu::frame() const {
    glm::ivec2 size = sizeOf(lines);
    return {glm::max(glm::min(position, screen - size), 0), size};
}

Rect Menu::moreFrame() const {
    Rect first = frame();
    glm::ivec2 size = sizeOf(lines[opened].more);
    glm::ivec2 place(first.position.x + first.size.x - 1, rowOf(first, opened).position.y - 1);
    if (place.x + size.x > screen.x) place.x = first.position.x - size.x + 1; // no room at the right side
    place.y = std::max(std::min(place.y, screen.y - size.y), 0);
    return {place, size};
}

void Menu::open(glm::ivec2 newPosition) {
    position = newPosition;
    opened = -1;
}

void Menu::update(glm::ivec2 newMouse, glm::ivec2 newScreen) {
    mouse = newMouse;
    screen = newScreen;
    if (hasMore() && moreFrame().has(mouse)) return;
    // Next to the menu, the second one stays open, so the mouse may take a short cut to it.
    if (int line = lineAt(lines, frame(), mouse); line >= 0) opened = line;
}

int Menu::pick() const {
    if (hasMore())
        if (int line = lineAt(lines[opened].more, moreFrame(), mouse); line >= 0) return lines[opened].more[line].number;
    int line = lineAt(lines, frame(), mouse);
    if (line < 0) return nothing;
    return lines[line].more.empty() ? lines[line].number : opensMore;
}

void Menu::drawLines(Ui& ui, const std::vector<Line>& list, Rect frame) const {
    drawFrame(ui, frame);
    for (int i = 0; i < int(list.size()); ++i) {
        Rect place = rowOf(frame, i);
        bool isOpened = &list == &lines && hasMore() && i == opened;
        if (isOpened || place.has(mouse)) ui.box(place.position, place.size, markColor);
        glm::vec4 color = list[i].possible ? bright : dim;
        ui.text(place.position + glm::ivec2(5, 3), list[i].label, color);
        if (!list[i].more.empty()) drawTextRight(ui, place.position + glm::ivec2(place.size.x - 4, 3), ">", color);
    }
}

void Menu::draw(Ui& ui) const {
    if (lines.empty()) return;
    drawLines(ui, lines, frame());
    const Line* pointed = nullptr;
    if (int line = lineAt(lines, frame(), mouse); line >= 0) pointed = &lines[line];
    if (hasMore()) {
        const std::vector<Line>& more = lines[opened].more;
        drawLines(ui, more, moreFrame());
        if (int line = lineAt(more, moreFrame(), mouse); line >= 0) pointed = &more[line];
    }
    if (pointed && !pointed->tip.empty()) drawTooltip(ui, mouse, screen, pointed->tip);
}
