#include "vox/debug/Profiler.h"

#include <algorithm>

namespace vox
{
    static constexpr std::chrono::milliseconds timeForNumbers(500);

    static float GetMilliseconds(std::chrono::steady_clock::duration time)
    {
        return std::chrono::duration<float, std::milli>(time).count();
    }

    // For all entries of a list: what this frame took
    static void CountFrame(std::vector<Profiler::Entry>& entries)
    {
        for (Profiler::Entry& entry : entries)
        {
            entry.sum += entry.now;
            entry.most = std::max(entry.most, entry.now);
            entry.now = 0;
        }
    }

    static void MakeNumbersOf(std::vector<Profiler::Entry>& entries, int frames)
    {
        for (Profiler::Entry& entry : entries)
        {
            entry.average = entry.sum / static_cast<float>(frames);
            entry.highest = entry.most;
            entry.calls = static_cast<float>(entry.count) / static_cast<float>(frames);
            entry.sum = entry.most = 0;
            entry.count = 0;
        }
    }

    void Profiler::SetEnabled(bool enabled)
    {
        m_WantsEnabled = enabled;
    }

    void Profiler::BeginFrame()
    {
        if (m_WantsEnabled && !m_Enabled) // starts again, without the old numbers
        {
            m_Entries.clear();
            m_GraphicsEntries.clear();
            m_History.fill(0);
            m_Frames = 0;
            m_LastNumbers = Clock::now();
        }
        m_Enabled = m_WantsEnabled;
        if (!m_Enabled) return;

        if (m_Entries.empty()) m_Entries.push_back({.name = "Whole frame"});
        ++m_Entries[0].count;
        m_Running.push_back({0, Clock::now()});
    }

    void Profiler::EndFrame()
    {
        if (!m_Enabled) return;
        End();
        m_History[m_HistoryStart] = m_Entries[0].now;
        m_HistoryStart = (m_HistoryStart + 1) % historySize;
        CountFrame(m_Entries);
        CountFrame(m_GraphicsEntries);
        ++m_Frames;
        if (Clock::now() - m_LastNumbers >= timeForNumbers) MakeNumbers();
    }

    void Profiler::MakeNumbers()
    {
        MakeNumbersOf(m_Entries, m_Frames);
        MakeNumbersOf(m_GraphicsEntries, m_Frames);
        m_Frames = 0;
        m_LastNumbers = Clock::now();
    }

    void Profiler::Begin(const std::string& name)
    {
        const int parent = m_Running.back().entry;
        int found = -1;
        for (int child : m_Entries[parent].children)
            if (m_Entries[child].name == name) found = child;
        if (found < 0)
        {
            found = static_cast<int>(m_Entries.size());
            m_Entries.push_back({.name = name});
            m_Entries[parent].children.push_back(found);
        }
        ++m_Entries[found].count;
        m_Running.push_back({found, Clock::now()});
    }

    void Profiler::End()
    {
        const Running& running = m_Running.back();
        m_Entries[running.entry].now += GetMilliseconds(Clock::now() - running.start);
        m_Running.pop_back();
    }

    void Profiler::AddGraphicsTime(const std::string& name, float milliseconds)
    {
        if (!m_Enabled) return;
        auto entry = std::find_if(m_GraphicsEntries.begin(), m_GraphicsEntries.end(), [&](const Entry& entry) { return entry.name == name; });
        if (entry == m_GraphicsEntries.end()) entry = m_GraphicsEntries.insert(entry, {.name = name});
        entry->now += milliseconds;
        ++entry->count;
    }

    Profiler& GetProfiler()
    {
        static Profiler profiler;
        return profiler;
    }

    // It remembers if it measures, so it can't end what it didn't begin. Outside of a frame, as in server.exe, nothing is switched on
    ProfileScope::ProfileScope(const std::string& name)
        : m_Measures(GetProfiler().IsEnabled())
    {
        if (m_Measures) GetProfiler().Begin(name);
    }

    ProfileScope::~ProfileScope()
    {
        if (m_Measures) GetProfiler().End();
    }
}
