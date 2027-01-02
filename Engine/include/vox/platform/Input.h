#pragma once

#include "vox/core/ClientOnly.h"

#include <glm/glm.hpp>
#include <string>

struct GLFWwindow;

namespace vox
{
    // The numbers are those of GLFW. A key is its place on a US keyboard, not its letter, so WASD stays together on any layout.
    // clang-format off: or each key gets a line of its own
    enum class Key
    {
        Space = 32,
        Num0 = 48, Num1, Num2, Num3, Num4, Num5, Num6, Num7, Num8, Num9,
        A = 65, B, C, D, E, F, G, H, I, J, K, L, M, N, O, P, Q, R, S, T, U, V, W, X, Y, Z,
        Escape = 256, Enter, Tab, Backspace, Insert, Delete, Right, Left, Down, Up,
        F1 = 290, F2, F3, F4, F5, F6, F7, F8, F9, F10, F11, F12,
        Shift = 340, Control, Alt,
        MouseLeft = 400, MouseRight, MouseMiddle, // ours: 400 + the button of GLFW
        Count = 408
    };
    // clang-format on

    // For the player, such as "Tab" or "W". For a letter it is the one that is printed on his keyboard.
    std::string GetKeyName(Key key);

    // What the keyboard and the mouse did in this frame.
    class Input
    {
    public:
        bool IsDown(Key key) const { return m_Down[int(key)]; }           // held right now
        bool WasPressed(Key key) const { return m_Pressed[int(key)]; }    // went down in this frame
        bool WasReleased(Key key) const { return m_Released[int(key)]; }  // went up in this frame
        glm::vec2 GetMouse() const { return m_Mouse; }                    // in pixels, from the top left corner
        float GetWheel() const { return m_Wheel; }                        // steps in this frame, positive is away from you

        // What was written in this frame, as the keyboard and Shift make it, and again while a key is held. Only English letters, numbers and signs.
        // '\b' takes the last letter away.
        const std::string& GetTypedText() const { return m_TypedText; }

        // Someone else used it in this frame, such as a window in front of the game. So for the game nothing happened
        void TakeMouse();
        void TakeKeys();

    private:
        friend class Window;
        void Connect(GLFWwindow* window);
        void Poll(); // starts a new frame
        void SetKey(int key, int action);
        void Forget(int first, int end); // the keys from first on, without end

        GLFWwindow* m_Window = nullptr;
        bool m_Down[int(Key::Count)] = {};
        bool m_Pressed[int(Key::Count)] = {};
        bool m_Released[int(Key::Count)] = {};
        glm::vec2 m_Mouse{0};
        float m_Wheel = 0;
        std::string m_TypedText;
    };
}
