#pragma once
#include "style.h"

// The lines that a right click opens. What they do is up to its owner.
struct Menu {
    struct Line {
        std::string label;
        bool possible = true;            // or it is gray
        std::vector<std::string> tip{}; // shows when the mouse is on it, such as why it is gray
    };
    std::vector<Line> lines;
    glm::ivec2 position{0}; // its top left corner in UI pixels, and moved when it doesn't fit on the screen

    int lineAt(glm::ivec2 mouse, glm::ivec2 screen) const; // -1 for none
    void draw(Ui& ui, glm::ivec2 mouse, glm::ivec2 screen) const;

private:
    Rect whole(glm::ivec2 screen) const;
    Rect line(int number, glm::ivec2 screen) const;
};
