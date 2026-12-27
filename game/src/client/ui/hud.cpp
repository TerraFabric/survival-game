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

void Hud::render(Ui& ui, const bool (&isOpen)[buttonCount], float burden) const {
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

    Rect sign{{screen.x - 40, 56}, {34, 36}};
    if (burden > 0) {
        bool most = burden > 0.9f;
        drawPicture(ui, "sign", sign.position + glm::ivec2(2, 3), {0, 0, 0, 0.35f});
        drawPicture(ui, "sign", sign.position);
        drawPicture(ui, "tape4", sign.position + glm::ivec2(7, -6));
        drawIcon(ui, Icon::Weight, sign.position + 5, 1, true);
        if (most) drawFilled(ui, "underline", {sign.position + glm::ivec2(6, 30), {22, 3}});
        if (sign.has(mouse))
            drawTooltip(ui, mouse, screen, {most ? "At your limit" : "Heavy", "You walk slower and can't run.", "Put something down to fix it."});
    }
    for (int i = 0; i < buttonCount; ++i)
        if (button(i).has(mouse)) drawTooltip(ui, mouse, screen, {names[i], keyName(keyOf(actions[i]))});
}
