#pragma once
#include "shared/needs.h"
#include "style.h"

class Input;

// The small parts of the interface that are always visible: a column of buttons that grows from the bottom left corner up,
// and signs at the right edge that tell how the player is doing.
class Hud {
public:
    enum Button { Inventory, SkillList, Craft, Build, buttonCount, NoButton }; // from the bottom to the top
    Button update(const Input& input); // which one was clicked
    bool hasMouse() const;
    void render(Ui& ui, const bool (&isOpen)[buttonCount], float burden, const Condition* condition) const; // no condition before the server has sent it

private:
    static constexpr int buttonSize = 40; // UI pixels
    Rect sign(int number) const { return {{screen.x - 40, 56 + number * 44}, {34, 36}}; } // from the top down
    void drawSign(Ui& ui, Rect place) const; // only the paper
    Rect button(int number) const { return {{0, screen.y - (number + 1) * buttonSize}, {buttonSize + 8, buttonSize}}; }

    glm::ivec2 screen{0}, mouse{0};
};
