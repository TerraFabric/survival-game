#pragma once
#include <string>

class Input;
class Window;
union SDL_Event;

// Dear ImGui: plain windows with buttons and sliders, for tools that only we use, such as the debug window.
// It has no objects for them. Code that runs every frame says which windows there are, such as ImGui::Button("Kill").
// This class connects it to our window. What players see is made with Ui instead.
class DebugUi {
public:
    explicit DebugUi(const Window& window);
    ~DebugUi();
    DebugUi(const DebugUi&) = delete;
    DebugUi& operator=(const DebugUi&) = delete;

    void handleEvent(const SDL_Event& event);
    void newFrame();
    Input leftOver(const Input& input) const; // without the mouse while it is over one of these windows, and without the keyboard while someone types in one
    void present(); // draws them over everything else

private:
    std::string places; // the file that remembers where the windows were
};
