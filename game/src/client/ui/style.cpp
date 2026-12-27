#include "style.h"
#include <algorithm>
#include <glm/gtc/constants.hpp>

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

// One stroke that goes around almost twice, like someone in a hurry: a bit tilted, never quite the same way,
// and without closing. The width decides how, so each word gets its own circle, and it doesn't change while it shows.
void drawRing(Ui& ui, glm::ivec2 position, int width, int lineHeight) {
    const float phase = float(width) * 1.7f, start = -2.4f + 0.5f * glm::sin(phase), length = 1.85f * glm::two_pi<float>();
    const glm::vec2 middle = glm::vec2(position) + glm::vec2(width, lineHeight) / 2.0f;
    const glm::vec2 radius(float(width) / 2 + 2 + 0.35f * float(lineHeight), float(lineHeight) / 2 - 0.5f);
    const float wobble = float(lineHeight) / 20; // pixels
    const int steps = int(1.8f * length * radius.x) + 40; // enough to leave no gaps
    glm::ivec2 last(-1);
    for (int i = 0; i <= steps; ++i) {
        const float part = float(i) / float(steps), angle = start + part * length;
        glm::vec2 way(glm::cos(angle), glm::sin(angle));
        way.x = glm::sign(way.x) * glm::pow(glm::abs(way.x), 0.8f); // a bit square, or it would cut through the first and the last letter
        glm::vec2 place = way * radius * (1 + 0.05f * glm::sin(angle * 0.5f + phase));
        place += wobble * glm::vec2(1.6f * glm::sin(angle * 0.7f + phase), glm::sin(angle * 0.45f + 2 * phase) + 0.5f * glm::sin(angle * 2.3f + phase));
        place.y -= place.x * 0.03f; // up to the right
        const glm::ivec2 pixel(glm::round(middle + place));
        if (pixel == last) continue;
        last = pixel;
        const float pressure = 0.8f + 0.2f * glm::sin(angle * 1.3f + phase);
        ui.box(pixel, {1, 1}, glm::vec4(glm::vec3(redInk), part > 0.93f ? 0.5f * pressure : pressure)); // lifting the pencil at the end
    }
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
