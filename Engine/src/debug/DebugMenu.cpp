#include "vox/debug/DebugMenu.h"

#include "vox/debug/Profiler.h"
#include "vox/platform/Window.h"

#include <backends/imgui_impl_glfw.h>
#include <backends/imgui_impl_opengl3.h>
#include <imgui.h>

#include <algorithm>

namespace vox
{
    static constexpr float slowFrame = 1000.0f / 60; // in milliseconds. What takes longer than this is red in the graph
    static constexpr float notable = 1;              // in milliseconds. So slow things are yellow in the list

    DebugMenu::DebugMenu(Window& window)
        : m_Window(window)
    {
        ImGui::CreateContext();
        ImGui::GetIO().IniFilename = nullptr; // or it writes a file into the folder where the game was started
        ImGui::StyleColorsDark();
        ImGui_ImplGlfw_InitForOpenGL(window.GetHandle(), true); // it also hears the keys and the mouse, and tells them on to our Input
        ImGui_ImplOpenGL3_Init("#version 450 core");
    }

    DebugMenu::~DebugMenu()
    {
        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
    }

    void DebugMenu::Begin(Input& input, Key key)
    {
        if (input.WasPressed(key)) m_IsOpen = !m_IsOpen;
        GetProfiler().SetEnabled(m_IsOpen);
        if (!m_IsOpen) return;
        if (ImGui::GetIO().WantCaptureMouse) input.TakeMouse(); // from the last frame, so a click that opens something else stays in the game
        if (ImGui::GetIO().WantTextInput) input.TakeKeys();
    }

    static void DrawGraph()
    {
        const Profiler& profiler = GetProfiler();
        const auto& history = profiler.GetHistory();
        const float highest = std::max(slowFrame * 1.5f, *std::max_element(history.begin(), history.end()));
        const ImVec2 size(ImGui::GetContentRegionAvail().x, 70), corner = ImGui::GetCursorScreenPos();
        ImDrawList& list = *ImGui::GetWindowDrawList();
        list.AddRectFilled(corner, {corner.x + size.x, corner.y + size.y}, IM_COL32(20, 22, 26, 255));

        const float width = size.x / Profiler::historySize;
        for (int i = 0; i < Profiler::historySize; ++i)
        {
            const float time = history[(profiler.GetHistoryStart() + i) % Profiler::historySize];
            const float x = corner.x + static_cast<float>(i) * width, bottom = corner.y + size.y;
            const ImU32 color = time > slowFrame * 1.05f ? IM_COL32(220, 90, 70, 255) : IM_COL32(110, 180, 110, 255);
            list.AddRectFilled({x, bottom - time / highest * size.y}, {x + width, bottom}, color);
        }
        const float line = corner.y + size.y * (1 - slowFrame / highest);
        list.AddLine({corner.x, line}, {corner.x + size.x, line}, IM_COL32(255, 255, 255, 90));
        list.AddText({corner.x + 4, line - 15}, IM_COL32(255, 255, 255, 140), "60 per second");
        ImGui::Dummy(size);
    }

    static void WriteNumbers(const Profiler::Entry& entry)
    {
        const ImVec4 color = entry.average >= notable ? ImVec4(1, 0.8f, 0.35f, 1) : ImGui::GetStyleColorVec4(ImGuiCol_Text);
        ImGui::TableNextColumn();
        ImGui::TextColored(color, "%.2f", entry.average);
        ImGui::TableNextColumn();
        ImGui::Text("%.2f", entry.highest);
        ImGui::TableNextColumn();
        ImGui::Text("%.1f", entry.calls);
    }

    static void DrawEntry(const std::vector<Profiler::Entry>& entries, int number, bool slowestFirst)
    {
        const Profiler::Entry& entry = entries[number];
        const int flags = ImGuiTreeNodeFlags_SpanAvailWidth | ImGuiTreeNodeFlags_DefaultOpen | (entry.children.empty() ? ImGuiTreeNodeFlags_Leaf : 0);
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        const bool isOpen = ImGui::TreeNodeEx(entry.name.c_str(), flags);
        WriteNumbers(entry);
        if (!isOpen) return;

        std::vector<int> children = entry.children;
        if (slowestFirst) std::stable_sort(children.begin(), children.end(), [&](int a, int b) { return entries[a].average > entries[b].average; });
        for (int child : children) DrawEntry(entries, child, slowestFirst);
        ImGui::TreePop();
    }

    static bool BeginTable(const char* name)
    {
        if (!ImGui::BeginTable(name, 4, ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerV)) return false;
        ImGui::TableSetupColumn(name, ImGuiTableColumnFlags_WidthStretch);
        for (const char* title : {"ms", "highest", "calls"}) ImGui::TableSetupColumn(title, ImGuiTableColumnFlags_WidthFixed, 55);
        ImGui::TableHeadersRow();
        return true;
    }

    static void DrawProfiler(bool slowestFirst)
    {
        const std::vector<Profiler::Entry>& entries = GetProfiler().GetEntries();
        if (entries.empty() || entries[0].average == 0) // nothing was measured yet
        {
            ImGui::TextUnformatted("Measuring...");
            return;
        }
        ImGui::Text("%.0f frames per second, %.2f ms each", 1000 / entries[0].average, entries[0].average);
        DrawGraph();
        if (BeginTable("Processor"))
        {
            DrawEntry(entries, 0, slowestFirst);
            ImGui::EndTable();
        }
        if (BeginTable("Graphics card"))
        {
            for (int i = 0; i < static_cast<int>(GetProfiler().GetGraphicsEntries().size()); ++i) DrawEntry(GetProfiler().GetGraphicsEntries(), i, false);
            ImGui::EndTable();
        }
    }

    void DebugMenu::Draw()
    {
        if (!m_IsOpen) return;
        ProfileScope scope("Debug menu");
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        ImGui::SetNextWindowPos({20, 20}, ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize({470, 620}, ImGuiCond_FirstUseEver);
        if (ImGui::Begin("Debug", &m_IsOpen))
        {
#ifndef NDEBUG
            ImGui::TextColored({1, 0.8f, 0.35f, 1}, "This is a Debug build, which is many times slower than Release.");
#endif
            if (ImGui::Checkbox("Wait for the screen (VSync)", &m_WaitsForScreen)) m_Window.SetWaitsForScreen(m_WaitsForScreen);
            ImGui::SameLine();
            ImGui::Checkbox("Slowest first", &m_SlowestFirst);
            DrawProfiler(m_SlowestFirst);
        }
        ImGui::End();

        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    }
}
