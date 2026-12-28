#include "engine/platform/input.h"
#include <SDL3/SDL.h>
#include <algorithm>

// Our numbers are the scancodes of SDL, and the mouse buttons come after them.
static const int mouseStart = SDL_SCANCODE_COUNT;
static_assert(int(Key::A) == SDL_SCANCODE_A && int(Key::B) == SDL_SCANCODE_B && int(Key::C) == SDL_SCANCODE_C && int(Key::D) == SDL_SCANCODE_D);
static_assert(int(Key::K) == SDL_SCANCODE_K && int(Key::R) == SDL_SCANCODE_R && int(Key::S) == SDL_SCANCODE_S && int(Key::W) == SDL_SCANCODE_W);
static_assert(int(Key::Enter) == SDL_SCANCODE_RETURN && int(Key::Escape) == SDL_SCANCODE_ESCAPE && int(Key::Tab) == SDL_SCANCODE_TAB);
static_assert(int(Key::Space) == SDL_SCANCODE_SPACE && int(Key::Shift) == SDL_SCANCODE_LSHIFT);
static_assert(int(Key::Z) == SDL_SCANCODE_Z && int(Key::Control) == SDL_SCANCODE_LCTRL && int(Key::Delete) == SDL_SCANCODE_DELETE);
static_assert(int(Key::PageUp) == SDL_SCANCODE_PAGEUP && int(Key::PageDown) == SDL_SCANCODE_PAGEDOWN);
static_assert(int(Key::MouseLeft) == mouseStart + SDL_BUTTON_LEFT && int(Key::MouseMiddle) == mouseStart + SDL_BUTTON_MIDDLE);
static_assert(int(Key::MouseRight) == mouseStart + SDL_BUTTON_RIGHT && int(Key::Count) == mouseStart + SDL_BUTTON_X2 + 1);

std::string keyName(Key key) {
    if (int(key) > mouseStart) {
        const char* const names[] = {"Left mouse", "Middle mouse", "Right mouse", "Mouse 4", "Mouse 5"};
        return names[int(key) - mouseStart - 1];
    }
    const SDL_Scancode code = SDL_Scancode(key);
    std::string name = SDL_GetKeyName(SDL_GetKeyFromScancode(code, SDL_KMOD_NONE, false)); // follows the layout of the keyboard
    bool known = !name.empty() && std::all_of(name.begin(), name.end(), [](char letter) { return letter >= ' ' && letter <= '~'; });
    if (!known) name = SDL_GetScancodeName(code); // our fonts don't have every letter
    return name.empty() ? "Key " + std::to_string(int(key)) : name;
}

Key Input::pressedKey() const {
    const bool* found = std::find(std::begin(pressed), std::end(pressed), true);
    return found == std::end(pressed) ? Key::None : Key(found - std::begin(pressed));
}

Input Input::withoutKeys() const {
    Input calm = *this;
    std::fill(std::begin(calm.down), std::end(calm.down), false);
    std::fill(std::begin(calm.pressed), std::end(calm.pressed), false);
    calm.typings.clear();
    return calm;
}

Input Input::withoutKeyboard() const {
    Input calm = *this;
    std::fill(calm.down, calm.down + mouseStart, false);
    std::fill(calm.pressed, calm.pressed + mouseStart, false);
    calm.typings.clear();
    return calm;
}

Input Input::withoutMouse() const {
    Input calm = *this;
    std::fill(calm.down + mouseStart, std::end(calm.down), false);
    std::fill(calm.pressed + mouseStart, std::end(calm.pressed), false);
    calm.wheelSteps = 0;
    return calm;
}

void Input::newFrame(glm::ivec2 windowSize) {
    window = windowSize;
    std::fill(std::begin(pressed), std::end(pressed), false);
    wheelSteps = 0;
    typings.clear();
}

void copyText(const std::string& text) { SDL_SetClipboardText(text.c_str()); }

// What a key does while writing. Those that only write a letter come as text instead.
static void addTyping(SDL_Keycode key, SDL_Keymod held, std::vector<Typing>& typings) {
    const bool shift = held & SDL_KMOD_SHIFT;
    const bool control = (held & SDL_KMOD_CTRL) && !(held & SDL_KMOD_ALT); // both together is AltGr, which writes letters
    auto add = [&](Typing::Kind kind) { typings.push_back({kind, "", shift, control}); };
    if (key == SDLK_BACKSPACE) add(Typing::Erase);
    if (key == SDLK_DELETE) add(Typing::EraseNext);
    if (key == SDLK_LEFT) add(Typing::Left);
    if (key == SDLK_RIGHT) add(Typing::Right);
    if (key == SDLK_HOME) add(Typing::Start);
    if (key == SDLK_END) add(Typing::End);
    if (!control) return;
    if (key == SDLK_A) add(Typing::SelectAll);
    if (key == SDLK_C) add(Typing::Copy);
    if (key == SDLK_X) add(Typing::Cut);
    if (key == SDLK_V) {
        char* copied = SDL_GetClipboardText();
        if (copied) typings.push_back({Typing::Text, copied});
        SDL_free(copied);
    }
}

void Input::handleEvent(const SDL_Event& event) {
    if (event.type == SDL_EVENT_MOUSE_WHEEL) wheelSteps += event.wheel.integer_y;
    if (event.type == SDL_EVENT_MOUSE_MOTION) mousePosition = {event.motion.x, event.motion.y};
    if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN || event.type == SDL_EVENT_MOUSE_BUTTON_UP) {
        const int button = mouseStart + event.button.button;
        if (button >= int(Key::Count)) return;
        if (event.button.down) pressed[button] = true;
        down[button] = event.button.down;
    }
    if (event.type == SDL_EVENT_TEXT_INPUT) typings.push_back({Typing::Text, event.text.text}); // follows the layout, unlike the keys below
    if (event.type == SDL_EVENT_KEY_DOWN) addTyping(event.key.key, event.key.mod, typings);
    if (event.type != SDL_EVENT_KEY_DOWN && event.type != SDL_EVENT_KEY_UP) return;
    const int key = event.key.scancode;
    if (key <= 0 || key >= mouseStart || key == SDL_SCANCODE_F11) return; // Application uses that one

    // Holding a key makes Windows repeat it. Only the first one is a press.
    if (event.key.down && !event.key.repeat) pressed[key] = true;
    down[key] = event.key.down;
}
