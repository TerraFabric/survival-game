#pragma once
#include "client/ui/art.h"

class Input;

// What a player sees after he died: how long he lived, and a button to start again as someone new.
class DeathScreen {
public:
    bool update(const Input& input, float seconds, bool covered); // while he is dead. True if he clicked the button
    void render(Ui& ui, float lived) const; // in seconds
    void reset() { time = 0; } // while he lives

private:
    Rect sheet() const;
    Rect button() const;

    glm::ivec2 screen{0}, mouse{0};
    float time = 0; // since he died, in seconds
};
