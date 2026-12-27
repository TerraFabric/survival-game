#include "search_field.h"
#include <algorithm>
#include <cctype>
#include <engine/platform/input.h>
#include <sstream>

static glm::ivec2 textStart(Rect place) { return place.position + glm::ivec2(3, -2); }
static int textRoom(Rect place) { return place.size.x - 24; }
static Rect clearButton(Rect place) { return {place.position + glm::ivec2(place.size.x - 14, 0), {14, place.size.y}}; }

void SearchField::update(const Input& input, Rect place, glm::ivec2 mouse, bool reachable) {
    if (input.wasPressed(Key::MouseLeft)) {
        if (!typing) editor = {};
        typing = reachable && place.has(mouse);
        if (typing && clearButton(place).has(mouse)) text.clear();
    }
    if (typing) editor.point(input, text, textStart(place), textRoom(place), mouse, place.has(mouse));
}

void SearchField::type(const Input& input) {
    editor.type(input, text, {.longest = 30});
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
    if (place.has(mouse) && !typing) ui.box(place.position, place.size - glm::ivec2(0, 3), shadeColor);
    drawFilled(ui, "underline", {place.position + glm::ivec2(0, 15), {place.size.x, 3}}, typing ? glm::vec4(1) : glm::vec4(1, 1, 1, 0.45f));
    if (text.empty() && !typing) {
        drawText(ui, Font::Hand, textStart(place), "Search..", softInk);
        return;
    }
    (typing ? editor : TextEditor()).draw(ui, text, textStart(place), textRoom(place), typing); // without a cursor or a selection when it only shows
    if (!text.empty()) drawText(ui, Font::Hand, clearButton(place).position + glm::ivec2(4, -3), "x", clearButton(place).has(mouse) ? ink : redInk);
}
