#pragma once
#include "client/ui/style.h"
#include "shared/skills.h"

class Input;

// A small window with the level and progress of every skill.
class SkillsScreen {
public:
    void toggle() { open = !open; }
    void update(const Input& input);
    void render(Ui& ui, const Skills& skills) const;
    bool isOpen() const { return open; }
    bool hasMouse() const { return mouseTaken; } // is the mouse over it, or dragging it?

private:
    Rect whole() const;
    Rect titleBar() const;
    Rect closeButton() const;
    Rect row(int number) const;

    bool open = false, moving = false, mouseTaken = false;
    glm::ivec2 offset{28, 170}; // from the top left corner, where the player wants it
    glm::ivec2 position{0};     // the same, but moved so that all of it is on the screen
    glm::ivec2 grabbed{0};
    glm::ivec2 screen{0}, mouse{0}; // in UI pixels, like all positions here
};
