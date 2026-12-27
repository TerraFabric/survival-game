#pragma once
#include "style.h"

class Input;

// The small parts of the interface that are always visible: buttons at the left edge,
// and signs at the right edge that tell how the player is doing.
class Hud {
public:
    enum Button { Inventory, SkillList, Craft, Build, buttonCount, NoButton };
    Button update(const Input& input); // which one was clicked
    bool hasMouse() const;
    void render(Ui& ui, const bool (&isOpen)[buttonCount], float burden) const;

private:
    Rect button(int number) const { return {{4, 60 + number * 21}, {18, 18}}; }

    glm::ivec2 screen{0}, mouse{0};
};
