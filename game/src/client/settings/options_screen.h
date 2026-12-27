#pragma once
#include "client/ui/panel.h"
#include "settings.h"
#include <optional>
#include <vector>

// The window where the player changes the settings, in the main menu and while playing. Everything changes right away.
class OptionsScreen {
public:
    void toggle();
    void update(const Input& input, Graphics& graphics); // the graphics that are in use now
    void render(Ui& ui, const Graphics& graphics) const;
    bool isOpen() const { return panel.open; }
    bool hasMouse() const { return panel.hasMouse(); }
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

    Panel panel{{180, 40}};
    Page page = GraphicsPage;
    std::optional<Action> waiting; // for a new key for this
};
