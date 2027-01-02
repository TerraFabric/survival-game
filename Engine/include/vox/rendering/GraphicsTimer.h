#pragma once

#include "vox/core/ClientOnly.h"

#include <array>
#include <string>

namespace vox
{
    // Measures how long the graphics card needs for what is drawn between Begin and End, and tells it to the Profiler.
    // The card works later than we do, so the answer of each frame is only read some frames later. Waiting for it would make everything slow.
    // Only one can run at a time, that is a rule of OpenGL.
    class GraphicsTimer
    {
    public:
        explicit GraphicsTimer(const std::string& name); // it needs OpenGL
        ~GraphicsTimer();
        GraphicsTimer(const GraphicsTimer&) = delete;
        GraphicsTimer& operator=(const GraphicsTimer&) = delete;

        void Begin();
        void End();

    private:
        struct Question
        {
            unsigned int id = 0;
            bool isOpen = false; // asked, and not answered yet
        };

        std::string m_Name;
        std::array<Question, 4> m_Questions; // one for each of the last frames
        int m_Next = 0;
        bool m_Running = false;
    };
}
