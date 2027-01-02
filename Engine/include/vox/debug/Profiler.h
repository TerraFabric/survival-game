#pragma once

#include <array>
#include <chrono>
#include <string>
#include <vector>

namespace vox
{
    // Measures where the time of a frame goes. Anything can be measured with one line, until the end of its block:
    //
    //     ProfileScope scope("Find a path");
    //
    // A scope inside of another one is listed below it. All systems of a Scene are measured already.
    // There is one profiler for the whole program, unlike the data of a scene: the renderer and the server are measured too, and they have no scene.
    // While it is switched off a scope costs nothing that one could notice. Only for the main thread.
    class Profiler
    {
    public:
        // In milliseconds for a whole frame, over the last half second. So the numbers stand still long enough to read them
        struct Entry
        {
            std::string name;
            std::vector<int> children; // their places in GetEntries
            float average = 0;
            float highest = 0;
            float calls = 0; // in each frame

            // Since the numbers above were made
            float sum = 0;
            float most = 0;
            float now = 0; // in this frame
            int count = 0;
        };

        static constexpr int historySize = 240; // frames

        void SetEnabled(bool enabled); // from the next frame on
        bool IsEnabled() const { return m_Enabled; }

        void BeginFrame();
        void EndFrame();
        void Begin(const std::string& name);
        void End();
        void AddGraphicsTime(const std::string& name, float milliseconds); // of the graphics card, which works at the same time as we do

        const std::vector<Entry>& GetEntries() const { return m_Entries; } // the first one is the whole frame
        const std::vector<Entry>& GetGraphicsEntries() const { return m_GraphicsEntries; }
        const std::array<float, historySize>& GetHistory() const { return m_History; } // milliseconds of the last frames, in a circle
        int GetHistoryStart() const { return m_HistoryStart; }                         // where the oldest one is

    private:
        using Clock = std::chrono::steady_clock;
        struct Running
        {
            int entry;
            Clock::time_point start;
        };

        void MakeNumbers(); // from what was counted

        bool m_Enabled = false;
        bool m_WantsEnabled = false;
        std::vector<Entry> m_Entries;
        std::vector<Entry> m_GraphicsEntries;
        std::vector<Running> m_Running; // each one inside of the one before
        std::array<float, historySize> m_History{};
        int m_HistoryStart = 0;
        int m_Frames = 0; // since the last numbers
        Clock::time_point m_LastNumbers;
    };

    Profiler& GetProfiler();

    class ProfileScope
    {
    public:
        explicit ProfileScope(const std::string& name);
        ~ProfileScope();
        ProfileScope(const ProfileScope&) = delete;
        ProfileScope& operator=(const ProfileScope&) = delete;

    private:
        bool m_Measures;
    };
}
