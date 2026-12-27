#pragma once
#include "style.h"

class Input;

// A window that the player can drag by its title bar and close. What is inside is up to its owner.
class Panel {
public:
    explicit Panel(glm::ivec2 offset) : offset(offset) {}

    // Call it first in every frame, before using the rest. Covered: another window is in front of it at the mouse.
    void update(const Input& input, glm::ivec2 size, bool covered);
    void draw(Ui& ui, const std::string& title) const; // the empty window

    bool open = false;
    bool hasMouse() const { return mouseTaken; } // is the mouse over it, or dragging it?
    bool isOver(Rect place) const { return mouseTaken && !moving && place.has(mouse); }

    // In UI pixels, like all positions here
    static const int titleHeight = 25, side = 9, bottom = 9; // what is inside should stay this far from the edges
    glm::ivec2 position{0}, size{0}; // of the whole window
    glm::ivec2 screen{0}, mouse{0};

private:
    Rect titleBar() const { return {position, {size.x, titleHeight}}; }
    Rect closeButton() const { return {position + glm::ivec2(size.x - 21, 4), glm::ivec2(16)}; }

    glm::ivec2 offset; // where the player wants it. The position is the same, but moved so that all of it is on the screen
    glm::ivec2 grabbed{0};
    bool moving = false, mouseTaken = false;
};
