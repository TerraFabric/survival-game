#include "hud.h"
#include "icons.h"
#include "style.h"
#include <engine/platform/input.h>

static const Rect button{{4, 60}, {18, 18}};

bool Hud::update(const Input& input) {
    screen = Ui::size(input.windowSize());
    mouse = Ui::toUi(input.mouse(), input.windowSize());
    return input.wasPressed(Key::MouseLeft) && button.has(mouse);
}

bool Hud::hasMouse() const { return button.has(mouse); }

void Hud::render(Ui& ui, bool inventoryOpen, float burden) const {
    drawFrame(ui, button, inventoryOpen ? barColor : backColor);
    if (button.has(mouse)) ui.box(button.position, button.size, markColor);
    drawIcon(ui, Icon::Backpack, button.position + 4);

    Rect sign{{screen.x - 22, 60}, {18, 18}};
    if (burden > 0) {
        bool most = burden > 0.9f;
        drawFrame(ui, sign, most ? glm::vec4(0.45f, 0.13f, 0.10f, 0.9f) : glm::vec4(0.42f, 0.32f, 0.08f, 0.9f));
        drawIcon(ui, Icon::Weight, sign.position + 4);
        if (sign.has(mouse))
            drawTooltip(ui, mouse, screen, {most ? "At your limit" : "Heavy", "You walk slower and can't run.", "Put something down to fix it."});
    }
    if (button.has(mouse)) drawTooltip(ui, mouse, screen, {"Inventory", "Tab"});
}
