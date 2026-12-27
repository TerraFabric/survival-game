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

std::vector<Menu::Level> Menu::levels() const {
    glm::ivec2 size = sizeOf(lines);
    std::vector<Level> all{{&lines, {glm::max(glm::min(position, screen - size), 0), size}}};
    bool toLeft = false; // once there is no room at the right side, the next ones go left too
    for (int number : opened) {
        const auto [list, frame] = all.back();
        if (number >= int(list->size()) || (*list)[number].more.empty()) break;
        const std::vector<Line>& more = (*list)[number].more;
        size = sizeOf(more);
        toLeft |= frame.position.x + frame.size.x - 1 + size.x > screen.x;
        glm::ivec2 place(toLeft ? frame.position.x - size.x + 1 : frame.position.x + frame.size.x - 1, rowOf(frame, number).position.y - 1);
        all.push_back({&more, {glm::max(glm::min(place, screen - size), 0), size}});
    }
    return all;
}

void Menu::open(glm::ivec2 newPosition) {
    position = newPosition;
    opened.clear();
}

// The last menu is in front, so all of these begin with that one.

void Menu::update(glm::ivec2 newMouse, glm::ivec2 newScreen) {
    mouse = newMouse;
    screen = newScreen;
    const std::vector<Level> all = levels();
    for (int i = int(all.size()) - 1; i >= 0; --i) {
        if (!all[i].frame.has(mouse)) continue; // outside of all of them, everything stays open
        if (int line = lineAt(*all[i].lines, all[i].frame, mouse); line >= 0) {
            opened.resize(i);
            opened.push_back(line);
        }
        return;
    }
}

int Menu::pick() const {
    const std::vector<Level> all = levels();
    for (int i = int(all.size()) - 1; i >= 0; --i) {
        if (!all[i].frame.has(mouse)) continue;
        int line = lineAt(*all[i].lines, all[i].frame, mouse);
        if (line < 0) return nothing;
        const Line& picked = (*all[i].lines)[line];
        return picked.more.empty() ? picked.number : opensMore;
    }
    return nothing;
}

void Menu::draw(Ui& ui) const {
    if (lines.empty()) return;
    const std::vector<Level> all = levels();
    const Line* pointed = nullptr;
    for (int i = 0; i < int(all.size()); ++i) {
        const auto [list, frame] = all[i];
        drawFrame(ui, frame);
        if (frame.has(mouse)) pointed = nullptr; // this one is in front
        for (int number = 0; number < int(list->size()); ++number) {
            const Line& line = (*list)[number];
            Rect place = rowOf(frame, number);
            bool isOpened = i + 1 < int(all.size()) && number == opened[i];
            if (isOpened || place.has(mouse)) ui.box(place.position, place.size, markColor);
            if (place.has(mouse)) pointed = &line;
            glm::vec4 color = line.possible ? bright : dim;
            ui.text(place.position + glm::ivec2(5, 3), line.label, color);
            if (!line.more.empty()) drawTextRight(ui, place.position + glm::ivec2(place.size.x - 4, 3), ">", color);
        }
    }
    if (!pointed || pointed->tip.empty()) return;
    // Not on top of the menu that the line opened, but under it.
    const Rect last = all.back().frame;
    drawTooltip(ui, pointed->more.empty() ? mouse : last.position + glm::ivec2(0, last.size.y), screen, pointed->tip);
}
