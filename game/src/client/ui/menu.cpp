#include "menu.h"
#include <algorithm>

static const int rowHeight = 17, side = 4, top = 7, bottom = 8; // UI pixels

static glm::ivec2 sizeOf(const std::vector<Menu::Line>& lines) {
    int width = 70;
    for (const Menu::Line& line : lines) width = std::max(width, textWidth(Font::Hand, line.label) + (line.more.empty() ? 30 : 40));
    return {width, int(lines.size()) * rowHeight + top + bottom};
}

static Rect rowOf(Rect frame, int number) {
    return {frame.position + glm::ivec2(side, top + number * rowHeight), {frame.size.x - 2 * side, rowHeight}};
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
        toLeft |= frame.position.x + frame.size.x - side + size.x > screen.x;
        glm::ivec2 place(toLeft ? frame.position.x - size.x + side : frame.position.x + frame.size.x - side, rowOf(frame, number).position.y - top);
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
        drawFilled(ui, "note", {frame.position + glm::ivec2(3, 4), frame.size}, {0, 0, 0, 0.35f});
        drawFilled(ui, "note", frame);
        if (i == 0) drawPicture(ui, "tape3", frame.position + glm::ivec2(frame.size.x / 2 - 11, -4));
        if (frame.has(mouse)) pointed = nullptr; // this one is in front
        for (int number = 0; number < int(list->size()); ++number) {
            const Line& line = (*list)[number];
            Rect place = rowOf(frame, number);
            bool isOpened = i + 1 < int(all.size()) && number == opened[i];
            const glm::ivec2 text = place.position + glm::ivec2(10, -1);
            const glm::vec4 color = line.possible ? ink : softInk;
            drawText(ui, Font::Hand, text, line.label, color);
            if (!line.more.empty()) drawTextRight(ui, text + glm::ivec2(place.size.x - 16, 0), ">", color, Font::Hand);
            if (place.has(mouse)) pointed = &line;
            if (isOpened || (place.has(mouse) && &all.back().frame == &all[i].frame)) drawRing(ui, text, textWidth(Font::Hand, line.label));
        }
    }
    if (!pointed || pointed->tip.empty()) return;
    // Not on top of the menu that the line opened, but under it.
    const Rect last = all.back().frame;
    drawTooltip(ui, pointed->more.empty() ? mouse : last.position + glm::ivec2(0, last.size.y), screen, pointed->tip);
}
