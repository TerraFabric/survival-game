#pragma once

#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <string>

#include "vox/platform/Input.h"

namespace vox
{
    class Window
    {
    public:
        Window(int width, int height, const std::string& title);
        ~Window();
        Window(const Window&) = delete;
        Window& operator=(const Window&) = delete;

        inline bool ShouldClose() const { return glfwWindowShouldClose(m_WindowHandle); } // someone clicked the X

        inline void PollEvents() { m_Input.Poll(); } // starts a new frame for the input
        inline const Input& GetInput() const { return m_Input; }
        inline void SwapBuffers() const { glfwSwapBuffers(m_WindowHandle); }

        inline GLFWwindow* GetHandle() const { return m_WindowHandle; } // only for the engine
        inline void SetWaitsForScreen(bool waits) { glfwSwapInterval(waits ? 1 : 0); } // VSync: one frame for each picture that the screen shows

        inline const std::string& GetTitle() const { return m_Title; }

        // In pixels. On some screens that is not the size that the window was created with.
        inline glm::ivec2 GetFramebufferSize() const
        {
            glm::ivec2 size;
            glfwGetFramebufferSize(m_WindowHandle, &size.x, &size.y);
            return size;
        }

    private:
        GLFWwindow* m_WindowHandle;
        std::string m_Title;
        Input m_Input;
    };
}