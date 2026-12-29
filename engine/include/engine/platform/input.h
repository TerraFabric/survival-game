#pragma once
#include <glm/glm.hpp>
#include <string>
#include <vector>

union SDL_Event; // private to the engine

// Every key of the keyboard has a number, which is its place and not its letter, so WASD stays together on any layout.
// Only the ones that our code calls by name are in this list.
enum class Key {
    None = 0,
    A = 4, B = 5, C = 6, D = 7, E = 8, H = 11, K = 14, M = 16, R = 21, S = 22, W = 26, Z = 29,
    Enter = 40, Escape = 41, Tab = 43, Space = 44, PageUp = 75, Delete = 76, PageDown = 78, Control = 224, Shift = 225,
    MouseLeft = 513, MouseMiddle = 514, MouseRight = 515, // and two more buttons that some mice have
    Count = 518
};
std::string keyName(Key key); // what is written on it, such as "Left Shift"

// One thing that someone did while writing, in the order in which it happened. A held key repeats it.
struct Typing {
    enum Kind { Text, Erase, EraseNext, Left, Right, Start, End, SelectAll, Copy, Cut } kind;
    std::string text{};  // typed or pasted, only for Text
    bool select = false; // Shift is held, so moving the cursor selects
    bool word = false;   // Ctrl is held, so it goes over a whole word
};
void copyText(const std::string& text); // to paste it somewhere, also in other programs

// Remembers which keys and mouse buttons are held, and what the mouse does.
class Input {
public:
    bool isDown(Key key) const { return down[int(key)]; }        // held right now
    bool wasPressed(Key key) const { return pressed[int(key)]; } // went down this frame
    Key pressedKey() const;                                      // any key that went down this frame, or None
    int wheel() const { return wheelSteps; }                     // steps this frame, positive is away from you

    const std::vector<Typing>& typing() const { return typings; } // this frame

    glm::vec2 mouse() const { return mousePosition; }            // in window pixels, from the top left corner
    glm::ivec2 windowSize() const { return window; }

    Input withoutKeys() const; // the same, but as if no key or button is used

    Input withoutKeyboard() const; // the same, but only the mouse is used, for while someone types

    Input withoutMouse() const; // the same, but no mouse button or wheel is used, for while the mouse is over a debug window

    // Application calls these.
    void newFrame(glm::ivec2 windowSize);
    void handleEvent(const SDL_Event& event);

private:
    bool down[int(Key::Count)] = {};
    bool pressed[int(Key::Count)] = {};
    int wheelSteps = 0;
    std::vector<Typing> typings;
    glm::vec2 mousePosition{0};
    glm::ivec2 window{0};
};
