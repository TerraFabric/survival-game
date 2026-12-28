#include "debug_ui.h"
#include "engine/files.h"
#include "engine/platform/input.h"
#include "window.h"
#include <imgui.h>
#include <imgui_impl_opengl3.h>
#include <imgui_impl_sdl3.h>

DebugUi::DebugUi(const Window& window) : places(userPath("debug_windows.ini")) {
    ImGui::CreateContext();
    ImGui::GetIO().IniFilename = places.c_str();
    ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;
    ImGui_ImplSDL3_InitForOpenGL(window.handle(), window.openGl());
    SDL_ResetHint(SDL_HINT_MOUSE_FOCUS_CLICKTHROUGH); // it changes this. The click that brings our window to the front should do nothing in the game
    ImGui_ImplOpenGL3_Init("#version 450");
    // It would turn typing off for the whole window after someone typed in one of its fields, and then ours stop working too.
    ImGui::GetPlatformIO().Platform_SetImeDataFn = nullptr;
}

DebugUi::~DebugUi() {
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();
}

void DebugUi::handleEvent(const SDL_Event& event) { ImGui_ImplSDL3_ProcessEvent(&event); }

void DebugUi::newFrame() {
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    ImGui::NewFrame();
}

Input DebugUi::leftOver(const Input& input) const {
    const ImGuiIO& io = ImGui::GetIO();
    const Input left = io.WantCaptureMouse ? input.withoutMouse() : input;
    return io.WantTextInput ? left.withoutKeyboard() : left;
}

void DebugUi::present() {
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}
