#pragma once
#include "style.h"

// The lines that a right click opens. A line can have more lines, which open next to it when the mouse is on it.
// What they do is up to its owner, who fills in the lines and gives each one a number.
class Menu {
public:
    struct Line {
        std::string label;
        int number = 0;                 // what pick() returns
        bool possible = true;           // or it is gray
        std::vector<std::string> tip{}; // shows when the mouse is on it, such as why it is gray
        std::vector<Line> more{};
    };
    std::vector<Line> lines;

    void open(glm::ivec2 newPosition); // in UI pixels, its top left corner. It moves when it doesn't fit on the screen
    void update(glm::ivec2 newMouse, glm::ivec2 newScreen); // every frame, after filling in the lines

    static const int nothing = -1, opensMore = -2;
    int pick() const; // the number of the line under the mouse, or one of these two
    void draw(Ui& ui) const;

private:
    bool hasMore() const { return opened >= 0 && opened < int(lines.size()) && !lines[opened].more.empty(); }
    Rect frame() const;
    Rect moreFrame() const; // of the second menu
    void drawLines(Ui& ui, const std::vector<Line>& list, Rect frame) const;

    glm::ivec2 position{0}, mouse{0}, screen{0};
    int opened = -1; // the line whose second menu shows
};
