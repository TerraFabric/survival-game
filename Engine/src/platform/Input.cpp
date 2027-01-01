#include "vox/platform/Input.h"

#include <GLFW/glfw3.h>
#include <algorithm>
#include <cctype>

namespace vox
{
    std::string GetKeyName(Key key)
    {
        switch (key)
        {
        case Key::Space: return "Space";
        case Key::Escape: return "Esc";
        case Key::Enter: return "Enter";
        case Key::Tab: return "Tab";
        case Key::Backspace: return "Backspace";
        case Key::Insert: return "Insert";
        case Key::Delete: return "Delete";
        case Key::Right: return "Right";
        case Key::Left: return "Left";
        case Key::Down: return "Down";
        case Key::Up: return "Up";
        case Key::Shift: return "Shift";
        case Key::Control: return "Ctrl";
        case Key::Alt: return "Alt";
        case Key::MouseLeft: return "Mouse left";
        case Key::MouseRight: return "Mouse right";
        case Key::MouseMiddle: return "Mouse middle";
        default: break;
        }
        if (key >= Key::F1 && key <= Key::F12) return "F" + std::to_string(int(key) - int(Key::F1) + 1);

        const char* name = int(key) < int(Key::MouseLeft) ? glfwGetKeyName(int(key), 0) : nullptr; // only for letters and numbers
        if (!name) return "?";
        std::string text = name;
        for (char& letter : text) letter = static_cast<char>(std::toupper(static_cast<unsigned char>(letter)));
        return text;
    }

    static Input& Get(GLFWwindow* window)
    {
        return *static_cast<Input*>(glfwGetWindowUserPointer(window));
    }

    void Input::Connect(GLFWwindow* window)
    {
        m_Window = window;
        glfwSetWindowUserPointer(window, this); // so the functions below find this Input

        glfwSetKeyCallback(window, [](GLFWwindow* window, int key, int, int action, int) {
            Get(window).SetKey(key, action);
            if (key == GLFW_KEY_BACKSPACE && action != GLFW_RELEASE) Get(window).m_TypedText += '\b';
        });
        glfwSetCharCallback(window, [](GLFWwindow* window, unsigned int letter) {
            if (letter >= ' ' && letter <= '~') Get(window).m_TypedText += static_cast<char>(letter);
        });
        glfwSetMouseButtonCallback(window, [](GLFWwindow* window, int button, int action, int) {
            Get(window).SetKey(int(Key::MouseLeft) + button, action);
        });
        glfwSetScrollCallback(window, [](GLFWwindow* window, double, double steps) {
            Get(window).m_Wheel += static_cast<float>(steps);
        });
    }

    void Input::Poll()
    {
        std::fill(std::begin(m_Pressed), std::end(m_Pressed), false);
        std::fill(std::begin(m_Released), std::end(m_Released), false);
        m_Wheel = 0;
        m_TypedText.clear();

        glfwPollEvents(); // calls the functions above for everything that happened

        // The mouse is in the units of the window, which are not pixels on every screen.
        double x, y;
        glm::ivec2 size, pixels;
        glfwGetCursorPos(m_Window, &x, &y);
        glfwGetWindowSize(m_Window, &size.x, &size.y);
        glfwGetFramebufferSize(m_Window, &pixels.x, &pixels.y);
        if (size.x > 0 && size.y > 0) // it is 0 when the window is minimized
            m_Mouse = glm::vec2(x, y) * glm::vec2(pixels) / glm::vec2(size);
    }

    void Input::TakeMouse()
    {
        Forget(int(Key::MouseLeft), int(Key::Count));
        m_Wheel = 0;
    }

    void Input::TakeKeys()
    {
        Forget(0, int(Key::MouseLeft));
        m_TypedText.clear();
    }

    void Input::Forget(int first, int end)
    {
        for (int key = first; key < end; ++key) m_Down[key] = m_Pressed[key] = m_Released[key] = false;
    }

    void Input::SetKey(int key, int action)
    {
        if (key < 0 || key >= int(Key::Count)) return; // a key that GLFW doesn't know

        if (action == GLFW_PRESS) m_Down[key] = m_Pressed[key] = true;
        if (action == GLFW_RELEASE)
        {
            m_Down[key] = false;
            m_Released[key] = true;
        }
    }
}
