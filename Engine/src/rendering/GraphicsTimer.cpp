#include "vox/rendering/GraphicsTimer.h"

#include "vox/debug/Profiler.h"

#include <glad/gl.h>

namespace vox
{
    GraphicsTimer::GraphicsTimer(const std::string& name)
        : m_Name(name)
    {
        for (Question& question : m_Questions) glCreateQueries(GL_TIME_ELAPSED, 1, &question.id);
    }

    GraphicsTimer::~GraphicsTimer()
    {
        for (const Question& question : m_Questions) glDeleteQueries(1, &question.id);
    }

    void GraphicsTimer::Begin()
    {
        if (!GetProfiler().IsEnabled()) return;

        Question& question = m_Questions[m_Next]; // the oldest one
        if (question.isOpen)
        {
            int isReady = 0;
            glGetQueryObjectiv(question.id, GL_QUERY_RESULT_AVAILABLE, &isReady);
            if (!isReady) return; // very late. This frame isn't measured
            GLuint64 nanoseconds = 0;
            glGetQueryObjectui64v(question.id, GL_QUERY_RESULT, &nanoseconds);
            GetProfiler().AddGraphicsTime(m_Name, static_cast<float>(static_cast<double>(nanoseconds) / 1'000'000));
        }
        glBeginQuery(GL_TIME_ELAPSED, question.id);
        question.isOpen = true;
        m_Running = true;
        m_Next = (m_Next + 1) % static_cast<int>(m_Questions.size());
    }

    void GraphicsTimer::End()
    {
        if (!m_Running) return;
        glEndQuery(GL_TIME_ELAPSED);
        m_Running = false;
    }
}
