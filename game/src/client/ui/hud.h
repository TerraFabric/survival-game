#pragma once
#include "shared/needs.h"
#include "style.h"

class Input;

// The small parts of the interface that are always visible: a column of buttons that grows from the bottom left corner up,
// and signs at the right edge that tell how the player is doing.
class Hud {
public:
    enum Button { Inventory, SkillList, Craft, Build, Body, WorldMap, buttonCount, NoButton }; // from the bottom to the top
    Button update(const Input& input, const Condition* condition, float seconds); // which one was clicked. No condition before the server has sent it
    bool hasMouse() const;
    void render(Ui& ui, const bool (&isOpen)[buttonCount], float burden, const Condition* condition) const;

private:
    static constexpr int buttonSize = 40; // UI pixels
    Rect sign(int number, int count) const; // from the top down. Closer together when there are many
    void drawSign(Ui& ui, Rect place, float bad) const; // only the paper. Bad is from 0 to 1: the worse, the redder
    Rect button(int number) const { return {{0, screen.y - (number + 1) * buttonSize}, {buttonSize + 8, buttonSize}}; }

    glm::ivec2 screen{0}, mouse{0};
    struct Seen { int level = -1; float shaking = 0; }; // the level that was shown last, and for how many more seconds the sign shakes
    std::vector<Seen> seen; // for each need
};
