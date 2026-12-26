#pragma once

union SDL_Event; // private to the engine

enum class Key { W, A, S, D, Space, Shift, Escape, Count };

// Remembers which keys are held.
class Input {
public:
    bool isDown(Key key) const { return down[int(key)]; }        // held right now
    bool wasPressed(Key key) const { return pressed[int(key)]; } // went down this frame

    // Application calls these.
    void newFrame();
    void handleEvent(const SDL_Event& event);

private:
    bool down[int(Key::Count)] = {};
    bool pressed[int(Key::Count)] = {};
};
