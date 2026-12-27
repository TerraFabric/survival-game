#include "panel.h"
#include <engine/platform/input.h>

void Panel::update(const Input& input, glm::ivec2 newSize, bool covered) {
    size = newSize;
    screen = Ui::size(input.windowSize());
    mouse = Ui::toUi(input.mouse(), input.windowSize());

    const glm::ivec2 most = screen - size;
    moving = moving && open && input.isDown(Key::MouseLeft);
    if (moving) offset = glm::max(glm::min(mouse - grabbed, most), glm::ivec2(0));
    position = glm::max(glm::min(offset, most), glm::ivec2(0));

    Rect whole{position, size};
    mouseTaken = open && (moving || (!covered && whole.has(mouse))); // before the click, because that can close it
    if (!mouseTaken || !input.wasPressed(Key::MouseLeft)) return;
    if (closeButton().has(mouse)) {
        open = false;
    } else if (titleBar().has(mouse)) {
        moving = true;
        grabbed = mouse - position;
    }
}

void Panel::draw(Ui& ui, const std::string& title) const {
    drawFrame(ui, {position, size});
    drawFrame(ui, titleBar(), barColor);
    ui.text(position + glm::ivec2(5, 3), title, bright);
    ui.text(closeButton().position + glm::ivec2(4, 3), "x", isOver(closeButton()) ? red : dim);
}
