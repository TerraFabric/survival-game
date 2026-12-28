#pragma once
#include "client/ui/panel.h"
#include "shared/skills.h"

// A window with the level and progress of every skill, in a column for each group.
class SkillsScreen {
public:
    SkillsScreen();
    void toggle() { panel.open = !panel.open; }
    void update(const Input& input, bool covered);
    void render(Ui& ui, const Skills& skills) const;
    bool isOpen() const { return panel.open; }
    bool hasMouse() const { return panel.hasMouse(); }

private:
    struct Column {
        std::string group;
        std::vector<SkillId> skills;
    };
    Rect row(int column, int line) const;

    std::vector<Column> columns;
    glm::ivec2 size{0}; // of the whole window, in UI pixels
    Panel panel{{36, 170}}; // next to the buttons
};
