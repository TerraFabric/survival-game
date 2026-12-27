#pragma once
#include <glm/glm.hpp>

class Input;
class Ui;

// The small parts of the interface that are always visible: a button at the left edge,
// and signs at the right edge that tell how the player is doing.
class Hud {
public:
    bool update(const Input& input); // was the inventory button clicked?
    bool hasMouse() const;
    void render(Ui& ui, bool inventoryOpen, float burden) const;

private:
    glm::ivec2 screen{0}, mouse{0};
};
