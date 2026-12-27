#include "style.h"
#include <algorithm>

void drawFrame(Ui& ui, Rect rect, glm::vec4 fill) {
    auto [place, size] = rect;
    ui.box(place, size, fill);
    ui.box(place, {size.x, 1}, frameColor);
    ui.box(place + glm::ivec2(0, size.y - 1), {size.x, 1}, frameColor);
    ui.box(place + glm::ivec2(0, 1), {1, size.y - 2}, frameColor);
    ui.box(place + glm::ivec2(size.x - 1, 1), {1, size.y - 2}, frameColor);
}

std::string fitText(std::string text, int width) {
    if (Ui::textWidth(text) <= width) return text;
    while (!text.empty() && Ui::textWidth(text + "..") > width) text.pop_back();
    return text + "..";
}

void drawTextRight(Ui& ui, glm::ivec2 end, const std::string& text, glm::vec4 color) {
    ui.text({end.x - Ui::textWidth(text), end.y}, text, color);
}

void drawTooltip(Ui& ui, glm::ivec2 mouse, glm::ivec2 screen, const std::vector<std::string>& lines) {
    glm::ivec2 size(0, int(lines.size()) * 10 + 5);
    for (const std::string& line : lines) size.x = std::max(size.x, Ui::textWidth(line) + 9);
    glm::ivec2 place = glm::min(mouse + glm::ivec2(9, 9), screen - size - 2);
    drawFrame(ui, {place, size});
    for (size_t i = 0; i < lines.size(); ++i)
        ui.text(place + glm::ivec2(5, 4 + int(i) * 10), lines[i], i == 0 ? bright : dim);
}
