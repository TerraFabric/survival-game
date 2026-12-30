#include "vox/platform/Input.h"

#include <GLFW/glfw3.h>
#include <algorithm>

namespace vox
{
    static Input &Get(GLFWwindow *window)
    {
        return *static_cast<Input *>(glfwGetWindowUserPointer(window));
    }

    void Input::Connect(GLFWwindow *window)
    {
        m_Window = window;
        glfwSetWindowUserPointer(window, this); // so the functions below find this Input

        glfwSetKeyCallback(window, [](GLFWwindow *window, int key, int, int action, int) {
            Get(window).SetKey(key, action);
        });
        glfwSetMouseButtonCallback(window, [](GLFWwindow *window, int button, int action, int) {
            Get(window).SetKey(int(Key::MouseLeft) + button, action);
        });
        glfwSetScrollCallback(window, [](GLFWwindow *window, double, double steps) {
            Get(window).m_Wheel += static_cast<float>(steps);
        });
    }

    void Input::Poll()
    {
        std::fill(std::begin(m_Pressed), std::end(m_Pressed), false);
        std::fill(std::begin(m_Released), std::end(m_Released), false);
        m_Wheel = 0;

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
