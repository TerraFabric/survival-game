#include "death_screen.h"
#include "client/ui/style.h"
#include "shared/day.h"
#include <engine/platform/input.h>
#include <format>

static const float falls = 2; // seconds until the page is there, so he sees what happened

Rect DeathScreen::sheet() const {
    const glm::ivec2 size(250, 124);
    return {(screen - size) / 2, size};
}
Rect DeathScreen::button() const { return {sheet().position + glm::ivec2(55, 92), {140, 20}}; }

bool DeathScreen::update(const Input& input, float seconds, bool covered) {
    screen = Ui::size(input.windowSize());
    mouse = Ui::toUi(input.mouse(), input.windowSize());
    time += seconds;
    return time > falls && !covered && button().has(mouse) && input.wasPressed(Key::MouseLeft);
}

void DeathScreen::render(Ui& ui, float lived) const {
    ui.box({0, 0}, screen + 1, {0.06f, 0.01f, 0.01f, 0.7f * glm::min(time / falls, 1.0f)});
    if (time <= falls) return;
    const int hours = int(lived / 60 / minutesPerDay * 24), days = hours / 24;
    auto count = [](int number, const char* word) { return std::format("{} {}{}", number, word, number == 1 ? "" : "s"); };
    const std::string how = "You survived " + (days > 0 ? count(days, "day") + " and " : "") + count(hours % 24, "hour") + ".";
    drawSheet(ui, sheet());
    auto middle = [&](int y, const std::string& text, glm::vec4 color) {
        drawText(ui, Font::Hand, sheet().position + glm::ivec2((sheet().size.x - textWidth(Font::Hand, text)) / 2, y), text, color);
    };
    middle(10, "You died", redInk);
    middle(32, how, ink);
    middle(54, "Your things are still on your body.", softInk);
    middle(92, "Start as someone new", ink);
    if (button().has(mouse)) drawRing(ui, sheet().position + glm::ivec2((sheet().size.x - textWidth(Font::Hand, "Start as someone new")) / 2, 92), textWidth(Font::Hand, "Start as someone new"));
}
