#pragma once
#include "client/ui/panel.h"
#include "settings.h"
#include <optional>
#include <string>
#include <utility>
#include <vector>

// The window where the player changes the settings, in the main menu and while playing. Everything changes right away.
class OptionsScreen {
public:
    // While playing, there is a button to leave the game. It asks once more, with this warning of one or two short lines.
    explicit OptionsScreen(std::vector<std::string> leaveWarning = {}) : leaveWarning(std::move(leaveWarning)) {}

    void toggle();
    void update(const Input& input, Graphics& graphics); // the graphics that are in use now
    void render(Ui& ui, const Graphics& graphics) const;
    bool isOpen() const { return panel.open; }
    bool hasMouse() const { return panel.hasMouse(); }
    bool wantsToLeave() const { return leaving; }
    bool isWaitingForKey() const { return waiting.has_value(); } // then no key should do anything else

private:
    enum Page { GraphicsPage, KeysPage, pageCount };
    struct Line {
        std::string label, value;
        bool possible = true;
        std::vector<std::string> tip{};
    };
    std::vector<Line> lines(const Graphics& graphics) const; // of the open page
    void change(int line, Graphics& graphics);

    Rect tab(int number) const;
    Rect row(int line) const;
    Rect resetButton() const;
    Rect leaveButton() const;
    Rect sureButton() const; // these two take its place when it was clicked
    Rect stayButton() const;
    glm::ivec2 windowSize() const;

    Panel panel{{180, 40}};
    Page page = GraphicsPage;
    std::optional<Action> waiting; // for a new key for this
    std::vector<std::string> leaveWarning; // empty in the main menu
    bool asking = false, leaving = false;
};
