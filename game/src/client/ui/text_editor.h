#pragma once
#include "style.h"
#include <string>

class Input;

// The cursor and the selection in one line of text, written by hand. The text itself belongs to someone else.
// "Shown" is what the player sees of it: the same text, or a star for each letter of a password.
class TextEditor {
public:
    static const int height = 20; // UI pixels

    struct Rules {
        size_t longest;      // letters
        bool spaces = true;
        bool secret = false; // can't be copied
    };
    // The keys: typing, erasing, moving, selecting with Shift or Ctrl+A, and Ctrl+C, X and V.
    void type(const Input& input, std::string& text, const Rules& rules);
    // The mouse: a click puts the cursor there, and dragging selects. The text starts at this place, and has this much room.
    void point(const Input& input, const std::string& shown, glm::ivec2 start, int room, glm::ivec2 mouse, bool onField);
    void selectAll(const std::string& text);
    void draw(Ui& ui, const std::string& shown, glm::ivec2 start, int room, bool showCursor) const;

private:
    int letterAt(const std::string& shown, int x) const;
    int fitting(const std::string& shown, int room) const; // how many letters there is room for, from the first one that shows
    void keepInView(const std::string& shown, int room);
    void replaceSelection(std::string& text, const std::string& with);

    int cursor = 0; // it stands before the letter with this number
    int other = 0;  // the other end of the selection, or the same as the cursor
    int first = 0;  // the first letter that shows, when there is not enough room for all of them
    bool shift = false, dragging = false;
};
