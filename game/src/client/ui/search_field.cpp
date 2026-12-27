#include "search_field.h"
#include <algorithm>
#include <cctype>
#include <engine/platform/input.h>
#include <sstream>

static Rect clearButton(Rect place) { return {place.position + glm::ivec2(place.size.x - 14, 0), {14, place.size.y}}; }

void SearchField::update(const Input& input, Rect place, glm::ivec2 mouse, bool reachable) {
    if (!input.wasPressed(Key::MouseLeft)) return;
    typing = reachable && place.has(mouse);
    if (typing && clearButton(place).has(mouse)) text.clear();
}

void SearchField::type(const Input& input) {
    const size_t longest = 30;
    for (char letter : input.typed()) {
        if (letter == '\b' && !text.empty()) text.pop_back();
        else if (letter >= ' ' && letter <= '~' && text.size() < longest) text += letter; // what our fonts have
    }
    if (input.wasPressed(Key::Escape)) text.clear();
    if (input.wasPressed(Key::Escape) || input.wasPressed(Key::Enter)) typing = false;
}

static std::string lower(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(), [](unsigned char letter) { return char(std::tolower(letter)); });
    return text;
}

bool SearchField::fits(const std::string& description) const {
    const std::string all = lower(description);
    std::istringstream words(lower(text));
    for (std::string word; words >> word;)
        if (all.find(word) == std::string::npos) return false;
    return true;
}

void SearchField::draw(Ui& ui, Rect place, glm::ivec2 mouse) const {
    const glm::ivec2 start = place.position + glm::ivec2(3, -2);
    if (place.has(mouse) && !typing) ui.box(place.position, place.size - glm::ivec2(0, 3), shadeColor);
    drawFilled(ui, "underline", {place.position + glm::ivec2(0, 15), {place.size.x, 3}}, typing ? glm::vec4(1) : glm::vec4(1, 1, 1, 0.45f));
    if (text.empty() && !typing) {
        drawText(ui, Font::Hand, start, "Search..", softInk);
        return;
    }
    std::string shown = text;
    while (textWidth(Font::Hand, shown) > place.size.x - 24) shown.erase(0, 1); // the end of a long one
    drawText(ui, Font::Hand, start, shown, ink);
    if (typing) ui.box(start + glm::ivec2(textWidth(Font::Hand, shown) + 1, 4), {1, 12}, ink);
    if (!text.empty()) drawText(ui, Font::Hand, clearButton(place).position + glm::ivec2(4, -3), "x", clearButton(place).has(mouse) ? ink : redInk);
}
