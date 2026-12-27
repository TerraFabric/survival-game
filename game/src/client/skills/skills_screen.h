#pragma once
#include "client/ui/panel.h"
#include "shared/skills.h"

// A small window with the level and progress of every skill.
class SkillsScreen {
public:
    void toggle() { panel.open = !panel.open; }
    void update(const Input& input, bool covered);
    void render(Ui& ui, const Skills& skills) const;
    bool isOpen() const { return panel.open; }
    bool hasMouse() const { return panel.hasMouse(); }

private:
    Rect row(int number) const;

    Panel panel{{36, 170}}; // next to the buttons
};
