#include "vox/platform/Window.h"
#include <glad/gl.h>
#include <stdexcept>

namespace vox
{
    Window::Window(int width, int height, const std::string& title)
        : m_Title(title)
    {
        if (!glfwInit())
        {
            throw std::runtime_error("Failed to initialize GLFW");
        }

        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 5);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

        m_WindowHandle = glfwCreateWindow(width, height, title.c_str(), nullptr, nullptr);
        if (!m_WindowHandle)
        {
            glfwTerminate();
            throw std::runtime_error("Failed to create GLFW window");
        }

        glfwMakeContextCurrent(m_WindowHandle);
        if (!gladLoadGL(glfwGetProcAddress))
        {
            glfwDestroyWindow(m_WindowHandle);
            glfwTerminate();
            throw std::runtime_error("Failed to initialize GLAD");
        }

        SetWaitsForScreen(true);
        m_Input.Connect(m_WindowHandle);
    }

    Window::~Window()
    {
        glfwDestroyWindow(m_WindowHandle);
        glfwTerminate();
    }

}