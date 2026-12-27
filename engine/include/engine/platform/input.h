#pragma once
#include <glm/glm.hpp>
#include <string>

union SDL_Event; // private to the engine

enum class Key { W, A, S, D, B, C, K, R, Space, Shift, Tab, Escape, Enter, MouseLeft, MouseRight, Count };

// Remembers which keys and mouse buttons are held, and what the mouse does.
class Input {
public:
    bool isDown(Key key) const { return down[int(key)]; }        // held right now
    bool wasPressed(Key key) const { return pressed[int(key)]; } // went down this frame
    int wheel() const { return wheelSteps; }                     // steps this frame, positive is away from you

    // The text that was typed or pasted this frame. A '\b' in it means: delete the letter before it.
    const std::string& typed() const { return text; }

    glm::vec2 mouse() const { return mousePosition; }            // in window pixels, from the top left corner
    glm::ivec2 windowSize() const { return window; }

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
