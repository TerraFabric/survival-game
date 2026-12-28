#pragma once
#include "client/ui/art.h"
#include "shared/professions.h"
#include <optional>

class Input;

// The page where a new survivor chooses what he did before. It stays until he has chosen.
class ProfessionScreen {
public:
    std::optional<ProfessionId> update(const Input& input, bool covered); // the one he starts with, if he clicked the button
    void render(Ui& ui) const;

private:
    Rect sheet() const;
    Rect row(int number) const;
    Rect button() const;

    glm::ivec2 screen{0}, mouse{0};
    bool covered = false; // is a window in front of it at the mouse?
    int selected = 0;
};
