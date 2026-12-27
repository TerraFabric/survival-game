#pragma once
#include "style.h"

class Input;

// The small parts of the interface that are always visible: a column of buttons that grows from the bottom left corner up,
// and signs at the right edge that tell how the player is doing.
class Hud {
public:
    enum Button { Inventory, SkillList, Craft, Build, buttonCount, NoButton }; // from the bottom to the top
    Button update(const Input& input); // which one was clicked
    bool hasMouse() const;
    void render(Ui& ui, const bool (&isOpen)[buttonCount], float burden) const;

private:
    static constexpr int buttonSize = 30; // UI pixels
    // Each shares one line with the next, or the line between them would be twice as thick.
    Rect button(int number) const { return {{0, screen.y - buttonSize - number * (buttonSize - 1)}, {buttonSize, buttonSize}}; }

    glm::ivec2 screen{0}, mouse{0};
};
