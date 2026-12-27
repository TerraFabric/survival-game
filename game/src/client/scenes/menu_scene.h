#pragma once
#include "client/network/connection.h"
#include "client/settings/options_screen.h"
#include "client/ui/style.h"
#include <engine/scene/scene.h>

// The first thing you see: play alone, host a game, or join one.
class MenuScene : public Scene {
public:
    // Filled in with these options. The problem is why the last game ended, or empty.
    explicit MenuScene(const GameOptions& options, const std::string& problem = "");
    void update(const Input& input, float seconds) override;
    void render(Renderer& renderer) override;

private:
    enum { Name, Address, Password, fieldCount };
    enum { PlayAlone, HostIt, JoinIt, ShowOptions, Quit, buttonCount };

    std::string& textOf(int field);
    void press(int button);
    glm::ivec2 book() const; // its top left corner
    Rect fieldBox(int field) const;
    Rect button(int number) const;

    GameOptions options;
    OptionsScreen optionsScreen;
    std::string problem;
    int active = Name; // the field that gets what you type
    float time = 0;    // makes the cursor blink
    glm::ivec2 screen{0}, mouse{0}; // in UI pixels
};
