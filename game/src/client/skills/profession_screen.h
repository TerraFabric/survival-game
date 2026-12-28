#pragma once
#include "client/ui/art.h"
#include "client/ui/text_editor.h"
#include "shared/professions.h"
#include <vector>

class Input;

// The page where a new survivor chooses who he is: his name, what he did before, how he looks and what he wears. It stays until he has chosen.
// The survivor himself stands next to it, see TryOn.
class ProfessionScreen {
public:
    bool update(const Input& input, bool covered); // true if he clicked the button to start
    void render(Ui& ui) const;
    const NewSurvivor& chosen() const { return survivor; }
    const std::string& chosenName() const { return name; } // can be empty. Then the server gives him one
    float middleOfRest() const; // of the screen next to the page: from 0 at the left side to 1

private:
    Rect sheet() const;
    Rect nameField() const;
    Rect row(int number) const;
    Rect choiceRow(int number) const; // the looks first, and then the clothes
    Rect button() const;
    Rect diceButton() const;

    void choose(ProfessionId profession); // and put on its clothes
    void change(int number, int step);    // to the next choice in this row, or the one before
    void throwDice();
    std::vector<int> clothesFor(Slot slot) const; // the ones he can start in, and -1 for none

    glm::ivec2 screen{0}, mouse{0};
    bool covered = false; // is a window in front of it at the mouse?
    bool isReady = false; // false until the first time
    NewSurvivor survivor;
    std::string name;
    TextEditor editor; // for the name, which is the only thing here to type
};
