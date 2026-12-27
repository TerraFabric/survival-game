#pragma once
#include <glm/glm.hpp>
#include <string>

union SDL_Event; // private to the engine

// Every key of the keyboard has a number, which is its place and not its letter, so WASD stays together on any layout.
// Only the ones that our code calls by name are in this list.
enum class Key {
    None = 0,
    A = 4, B = 5, C = 6, D = 7, K = 14, R = 21, S = 22, W = 26,
    Enter = 40, Escape = 41, Tab = 43, Space = 44, Shift = 225,
    MouseLeft = 513, MouseMiddle = 514, MouseRight = 515, // and two more buttons that some mice have
    Count = 518
};
std::string keyName(Key key); // what is written on it, such as "Left Shift"

// Remembers which keys and mouse buttons are held, and what the mouse does.
class Input {
public:
    bool isDown(Key key) const { return down[int(key)]; }        // held right now
    bool wasPressed(Key key) const { return pressed[int(key)]; } // went down this frame
    Key pressedKey() const;                                      // any key that went down this frame, or None
    int wheel() const { return wheelSteps; }                     // steps this frame, positive is away from you

    // The text that was typed or pasted this frame. A '\b' in it means: delete the letter before it.
    const std::string& typed() const { return text; }

    glm::vec2 mouse() const { return mousePosition; }            // in window pixels, from the top left corner
    glm::ivec2 windowSize() const { return window; }

    Input withoutKeys() const; // the same, but as if no key or button is used

    Input withoutKeyboard() const; // the same, but only the mouse is used, for while someone types

    // Application calls these.
    void newFrame(glm::ivec2 windowSize);
    void handleEvent(const SDL_Event& event);

private:
    bool down[int(Key::Count)] = {};
    bool pressed[int(Key::Count)] = {};
    int wheelSteps = 0;
    std::string text;
    glm::vec2 mousePosition{0};
    glm::ivec2 window{0};
};
