#include "hud.h"
#include "icons.h"
#include "client/settings/settings.h"
#include <engine/platform/input.h>

static const Icon icons[] = // in the order of Button
    {Icon::Backpack, Icon::Skills, Icon::Craft, Icon::Build};
static const char* const names[] = {"Inventory", "Skills", "Crafting", "Building"};
static const Action actions[] = {Action::Inventory, Action::Skills, Action::Crafting, Action::Building};

Hud::Button Hud::update(const Input& input) {
    screen = Ui::size(input.windowSize());
    mouse = Ui::toUi(input.mouse(), input.windowSize());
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

void Hud::drawSign(Ui& ui, Rect place) const {
    drawPicture(ui, "sign", place.position + glm::ivec2(2, 3), {0, 0, 0, 0.35f});
    drawPicture(ui, "sign", place.position);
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
    int signs = 0;
    if (burden > 0) {
        const Rect place = sign(signs++);
        const bool most = burden > 0.9f;
        drawSign(ui, place);
        drawIcon(ui, Icon::Weight, place.position + 5, 1, true);
        if (most) drawFilled(ui, "underline", {place.position + glm::ivec2(6, 30), {22, 3}});
        if (place.has(mouse)) tip = {most ? "At your limit" : "Heavy", "You walk slower and can't run.", "Put something down to fix it."};
    }
    for (int i = 0; condition && i < needCount(); ++i) {
        const NeedType& type = typeOf(NeedId(i));
        const int level = needLevel(NeedId(i), condition->needs[i]);
        if (level < 0) continue;
        const Rect place = sign(signs++);
        drawSign(ui, place);
        drawLetters(ui, type.icon, place.position + glm::ivec2(7, 6), 2);
        for (int mark = 0; mark <= level; ++mark) ui.box(place.position + glm::ivec2(5 + mark * 6, 29), {4, 3}, redInk); // more of them is worse
        if (place.has(mouse)) {
            tip = type.levels[level].about;
            tip.insert(tip.begin(), type.levels[level].name);
        }
    }
    if (!tip.empty()) drawTooltip(ui, mouse, screen, tip);
    for (int i = 0; i < buttonCount; ++i)
        if (button(i).has(mouse)) drawTooltip(ui, mouse, screen, {names[i], keyName(keyOf(actions[i]))});
}
