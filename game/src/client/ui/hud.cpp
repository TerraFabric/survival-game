#include "hud.h"
#include "icons.h"
#include "client/settings/settings.h"
#include <algorithm>
#include <engine/platform/input.h>

static const Icon icons[] = // in the order of Button
    {Icon::Backpack, Icon::Skills, Icon::Craft, Icon::Build, Icon::Health, Icon::Map};
static const char* const names[] = {"Inventory", "Skills", "Crafting", "Building", "Health", "Map"};
static const Action actions[] = {Action::Inventory, Action::Skills, Action::Crafting, Action::Building, Action::Health, Action::Map};

Hud::Button Hud::update(const Input& input, const Condition* condition, float seconds) {
    screen = Ui::size(input.windowSize());
    mouse = Ui::toUi(input.mouse(), input.windowSize());
    seen.resize(needCount());
    for (int i = 0; condition && i < needCount(); ++i) {
        const int level = condition->levels[i];
        seen[i].shaking = level > seen[i].level ? 1.0f : glm::max(0.0f, seen[i].shaking - seconds); // it got worse, so he should notice
        seen[i].level = level;
    }
    if (input.wasPressed(Key::MouseLeft))
        for (int i = 0; i < buttonCount; ++i)
            if (button(i).has(mouse)) return Button(i);
    return NoButton;
}

bool Hud::hasMouse() const {
    for (int i = 0; i < buttonCount; ++i)
        if (button(i).has(mouse)) return true;
    return false;
}

Rect Hud::sign(int number, int count) const {
    const int top = 56, height = 36, room = screen.y - top - height - 8;
    return {{screen.x - 40, top + number * std::min(44, room / std::max(1, count - 1))}, {34, height}};
}

void Hud::drawSign(Ui& ui, Rect place, float bad) const {
    drawPicture(ui, "sign", place.position + glm::ivec2(2, 3), {0, 0, 0, 0.35f});
    drawPicture(ui, "sign", place.position, glm::mix(glm::vec4(1), glm::vec4(1, 0.42f, 0.36f, 1), bad)); // the color is multiplied with the paper
    drawPicture(ui, "tape4", place.position + glm::ivec2(7, -6));
}

void Hud::render(Ui& ui, const bool (&isOpen)[buttonCount], float burden, const Condition* condition) const {
    for (int i = 0; i < buttonCount; ++i) {
        // Scraps of paper, each torn in another way and not quite in line. The one under the mouse moves a bit.
        const std::string scrap = "button" + std::to_string(i % 4 + 1);
        glm::ivec2 place = button(i).position + glm::ivec2(4 - 2 * (i % 2) + (button(i).has(mouse) ? 3 : 0), 0);
        drawPicture(ui, scrap, place + glm::ivec2(2, 3), {0, 0, 0, 0.35f});
        drawPicture(ui, scrap, place);
        drawIcon(ui, icons[i], place + glm::ivec2((buttonSize - bigIconSize) / 2, 3), 1, true);
        const std::string key = fitText(keyName(keyOf(actions[i])), buttonSize - 8);
        ui.text(place + glm::ivec2((buttonSize - Ui::textWidth(key)) / 2, 28), key, isOpen[i] ? ink : softInk);
        if (isOpen[i]) drawFilled(ui, "underline", {place + glm::ivec2(9, 35), {22, 3}});
    }

    std::vector<std::string> tip; // of the sign under the mouse
    int signs = 0, count = burden > 0;
    if (condition) count += int(std::count_if(condition->levels.begin(), condition->levels.end(), [](int level) { return level >= 0; }));
    if (burden > 0) {
        const Rect place = sign(signs++, count);
        const bool most = burden > 0.9f;
        drawSign(ui, place, most ? 1.0f : 0.3f);
        drawIcon(ui, Icon::Weight, place.position + 5, 1, true);
        if (place.has(mouse)) tip = {most ? "At your limit" : "Heavy", "You walk slower and can't run.", "Put something down to fix it."};
    }
    for (int i = 0; condition && i < needCount(); ++i) {
        const NeedType& type = typeOf(NeedId(i));
        const int level = condition->levels[i];
        if (level < 0) continue;
        Rect place = sign(signs++, count);
        if (i < int(seen.size())) place.position.x += int(glm::round(4 * seen[i].shaking * glm::sin(35 * seen[i].shaking))); // less and less
        drawSign(ui, place, float(level) / float(glm::max(1, int(type.levels.size()) - 1)));
        drawSprite(ui, type.sprite, place.position + 5);
        for (int mark = 0; mark <= level; ++mark) ui.box(place.position + glm::ivec2(5 + mark * 6, 30), {4, 3}, ink); // more of them is worse
        if (place.has(mouse)) {
            tip = type.levels[level].about;
            tip.insert(tip.begin(), type.levels[level].name);
        }
    }
    if (!tip.empty()) drawTooltip(ui, mouse, screen, tip);
    for (int i = 0; i < buttonCount; ++i)
        if (button(i).has(mouse)) drawTooltip(ui, mouse, screen, {names[i], keyName(keyOf(actions[i]))});
}
