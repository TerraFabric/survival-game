#pragma once
#include "text_editor.h"

class Input;

// A line to type in, which filters the list below it. Its owner says where it is, and asks what fits.
class SearchField {
public:
    static const int height = 19; // UI pixels

    // Every frame. A click on it starts typing, and a click anywhere else stops it. Not reachable: something is in front of it.
    void update(const Input& input, Rect place, glm::ivec2 mouse, bool reachable);
    // While typing, all keys belong here, and the rest of the game gets Input::withoutKeyboard. Enter stops, and Escape also clears it.
    void type(const Input& input);
    void draw(Ui& ui, Rect place, glm::ivec2 mouse) const;
    void clear() { *this = {}; }

    bool isTyping() const { return typing; }
    bool isEmpty() const { return text.empty(); }
    bool fits(const std::string& description) const; // has it all the words, in any order? Capital letters don't matter

private:
    std::string text;
    TextEditor editor;
    bool typing = false;
};
