#include "style.h"
#include <algorithm>

// The same shape in black, a bit lower.
static void drawShadow(Ui& ui, const std::string& name, Rect rect, glm::ivec2 offset) {
    drawFilled(ui, name, {rect.position + offset, rect.size}, {0, 0, 0, 0.35f});
}

void drawSheet(Ui& ui, Rect rect) {
    drawShadow(ui, "paper", rect, {3, 4});
    drawFilled(ui, "paper", rect);
    drawPicture(ui, "tape1", rect.position + glm::ivec2(18, -9));
    drawPicture(ui, "tape2", rect.position + glm::ivec2(rect.size.x - 60, -10));
}

void drawTitle(Ui& ui, glm::ivec2 position, const std::string& text) {
    drawText(ui, Font::Marker, position, text, ink);
    drawFilled(ui, "underline", {position + glm::ivec2(-3, 18), {std::max(textWidth(Font::Marker, text) + 6, 20), 3}});
}

void drawLabel(Ui& ui, Rect rect) {
    drawShadow(ui, "label", rect, {2, 2});
    drawFilled(ui, "label", rect);
}

void drawBar(Ui& ui, Rect rect, float part, glm::vec4 color) {
    auto [place, size] = rect;
    ui.box(place, size, ink);
    ui.box(place + 1, size - 2, paperColor);
    const int width = int(float(size.x - 2) * glm::clamp(part, 0.0f, 1.0f));
    if (width > 0) drawFilled(ui, "hatch", {place + 1, {width, size.y - 2}}, color);
}

void drawRing(Ui& ui, glm::ivec2 position, int width) {
    drawFilled(ui, "ring", {position - glm::ivec2(8, 0), {width + 16, 20}});
}

void drawScroll(Ui& ui, Rect list, int first, int shown, int count) {
    if (count <= shown) return;
    ui.box(list.position + glm::ivec2(list.size.x - 3, list.size.y * first / count), {2, list.size.y * shown / count}, softInk);
}

std::string fitText(std::string text, int width, Font font) {
    if (textWidth(font, text) <= width) return text;
    while (!text.empty() && textWidth(font, text + "..") > width) text.pop_back();
    return text + "..";
}

void drawTextRight(Ui& ui, glm::ivec2 end, const std::string& text, glm::vec4 color, Font font) {
    drawText(ui, font, {end.x - textWidth(font, text), end.y}, text, color);
}

void drawTooltip(Ui& ui, glm::ivec2 mouse, glm::ivec2 screen, const std::vector<std::string>& lines) {
    glm::ivec2 size(0, int(lines.size()) * 10 + 9);
    for (const std::string& line : lines) size.x = std::max(size.x, Ui::textWidth(line) + 13);
    glm::ivec2 place = glm::min(mouse + glm::ivec2(9, 9), screen - size - 3);
    drawLabel(ui, {place, size});
    for (size_t i = 0; i < lines.size(); ++i)
        ui.text(place + glm::ivec2(7, 6 + int(i) * 10), lines[i], i == 0 ? ink : softInk);
}
