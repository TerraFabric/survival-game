#pragma once

#include "vox/core/ClientOnly.h"

#include "vox/platform/Input.h"

namespace vox
{
    class Window;

    // A window over the game for the people who make it, and not for players. For now it shows the Profiler.
    // It is drawn with ImGui, which nobody outside of DebugMenu.cpp has to know.
    class DebugMenu
    {
    public:
        explicit DebugMenu(Window& window);
        ~DebugMenu();
        DebugMenu(const DebugMenu&) = delete;
        DebugMenu& operator=(const DebugMenu&) = delete;

        void Begin(Input& input, Key key); // the key opens and closes it. What the mouse and the keyboard do in it is taken out of the input
        void Draw();                       // over everything else

    private:
        Window& m_Window;
        bool m_IsOpen = false;
        bool m_SlowestFirst = true;
        bool m_WaitsForScreen = true;
    };
}
