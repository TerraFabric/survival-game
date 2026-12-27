#include "hud.h"
#include "icons.h"
#include <engine/platform/input.h>

static const Icon icons[] = // in the order of Button
    {Icon::Backpack, Icon::Skills, Icon::Craft, Icon::Build};
static const std::vector<std::string> tips[] = {{"Inventory", "Tab"}, {"Skills", "K"}, {"Crafting", "C"}, {"Building", "B"}};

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
        Rect place = button(i);
        drawFrame(ui, place, isOpen[i] ? barColor : backColor);
        if (place.has(mouse)) ui.box(place.position, place.size, markColor);
        const int scale = 2;
        drawIcon(ui, icons[i], place.position + (buttonSize - iconSize * scale) / 2, 1, scale);
    }

    Rect sign{{screen.x - 22, 60}, {18, 18}};
    if (burden > 0) {
        bool most = burden > 0.9f;
        drawFrame(ui, sign, most ? glm::vec4(0.45f, 0.13f, 0.10f, 0.9f) : glm::vec4(0.42f, 0.32f, 0.08f, 0.9f));
        drawIcon(ui, Icon::Weight, sign.position + 4);
        if (sign.has(mouse))
            drawTooltip(ui, mouse, screen, {most ? "At your limit" : "Heavy", "You walk slower and can't run.", "Put something down to fix it."});
    }
    for (int i = 0; i < buttonCount; ++i)
        if (button(i).has(mouse)) drawTooltip(ui, mouse, screen, tips[i]);
}
