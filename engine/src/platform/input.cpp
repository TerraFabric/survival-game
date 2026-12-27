#include "engine/platform/input.h"
#include <SDL3/SDL.h>
#include <algorithm>

// Scancodes are positions on the keyboard, so WASD stays in place on any layout.
static Key toKey(SDL_Scancode code) {
    switch (code) {
    case SDL_SCANCODE_W: return Key::W;
    case SDL_SCANCODE_A: return Key::A;
    case SDL_SCANCODE_S: return Key::S;
    case SDL_SCANCODE_D: return Key::D;
    case SDL_SCANCODE_B: return Key::B;
    case SDL_SCANCODE_R: return Key::R;
    case SDL_SCANCODE_C: return Key::C;
    case SDL_SCANCODE_K: return Key::K;
    case SDL_SCANCODE_SPACE: return Key::Space;
    case SDL_SCANCODE_LSHIFT: return Key::Shift;
    case SDL_SCANCODE_TAB: return Key::Tab;
    case SDL_SCANCODE_ESCAPE: return Key::Escape;
    case SDL_SCANCODE_RETURN: return Key::Enter;
    default: return Key::Count; // a key we don't use
    }
}

void Input::newFrame(glm::ivec2 windowSize) {
    window = windowSize;
    std::fill(std::begin(pressed), std::end(pressed), false);
    wheelSteps = 0;
    text.clear();
}

void Input::handleEvent(const SDL_Event& event) {
    if (event.type == SDL_EVENT_MOUSE_WHEEL) wheelSteps += event.wheel.integer_y;
    if (event.type == SDL_EVENT_MOUSE_MOTION) mousePosition = {event.motion.x, event.motion.y};
    if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN || event.type == SDL_EVENT_MOUSE_BUTTON_UP) {
        if (event.button.button != SDL_BUTTON_LEFT && event.button.button != SDL_BUTTON_RIGHT) return;
        Key button = event.button.button == SDL_BUTTON_LEFT ? Key::MouseLeft : Key::MouseRight;
        if (event.button.down) pressed[int(button)] = true;
        down[int(button)] = event.button.down;
    }
    if (event.type == SDL_EVENT_TEXT_INPUT) text += event.text.text; // follows the layout, unlike the keys below
    if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_BACKSPACE) text += '\b'; // again while it is held
    if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_V && (event.key.mod & SDL_KMOD_CTRL)) {
        char* copied = SDL_GetClipboardText();
        if (copied) text += copied;
        SDL_free(copied);
    }
    if (event.type != SDL_EVENT_KEY_DOWN && event.type != SDL_EVENT_KEY_UP) return;
    Key key = toKey(event.key.scancode);
    if (key == Key::Count) return;

    // Holding a key makes Windows repeat it. Only the first one is a press.
    if (event.key.down && !event.key.repeat) pressed[int(key)] = true;
    down[int(key)] = event.key.down;
}
