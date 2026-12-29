#pragma once
#include "client/network/connection.h"
#include "client/settings/options_screen.h"
#include "client/ui/text_editor.h"
#include "client/ui/style.h"
#include <engine/scene/scene.h>

// The first thing you see: a notebook where you choose to play alone, host a game, or join one.
// Each turns its page, to one that asks for what it needs. For your own worlds, there is a list of them on the left.
class MenuScene : public Scene {
public:
    // Filled in with these options. The problem is why the last game ended, or empty.
    explicit MenuScene(const GameOptions& options, const std::string& problem = "");
    void update(const Input& input, float seconds) override;
    void render(Renderer& renderer) override;

private:
    enum { World, Address, Password };
    enum { PlayAlone, HostIt, JoinIt, ShowOptions, Quit, EditMap };
#ifdef NDEBUG
    static const int buttonCount = EditMap; // the map editor is only for us, so it is not in the Release build that friends get
#else
    static const int buttonCount = EditMap + 1;
#endif

    std::vector<int> fields() const; // the ones on the second page
    bool canType(int field) const { return field != World || world < 0; } // the name of a world stays as it is
    void chooseWorld(int number);
    Rect worldLine(int line) const; // in the list. Line 0 is for a new one
    void updateWorlds(const Input& input);
    bool canDelete() const { return options.mode != GameOptions::JoinGame && world >= 0; }
    Rect deleteLine(int part) const; // 0 asks to delete the chosen world, 1 is yes and 2 is no
    void updateDeleting(); // after a click
    void drawWorlds(Ui& ui) const;
    std::string& textOf(int field);
    void press(int button);  // on the first page
    void turnTo(GameOptions::Mode mode); // the second page, for this
    void start(GameOptions::Mode mode);
    std::string shownText(int field); // stars for the password
    void activate(int field);         // select it, so typing replaces what is there
    bool isTurning() const { return turned != (second ? 1.0f : 0.0f); }
    glm::ivec2 book() const; // its top left corner
    Rect fieldBox(int line) const;
    glm::ivec2 textStart(int line) const; // of what is typed in it
    Rect button(int number) const;
    Rect secondButton(int number) const; // to start, and to go back

    void drawFirstLeft(Ui& ui) const;
    void drawFirstRight(Ui& ui) const;
    void drawSecondLeft(Ui& ui) const;
    void drawSecondRight(Ui& ui);

    GameOptions options;
    OptionsScreen optionsScreen;
    std::string problem;
    std::vector<std::string> worlds; // the names of our own
    int world = -1;                  // the chosen one, or -1 for a new one
    bool isAsking = false;           // if he really wants to delete it
    int firstWorld = 0;              // the first one that shows, in a long list
    int active = World; // the field that gets what you type
    TextEditor editor; // for that one
    bool second = false; // is the second page the one to show?
    float turned = 0;    // how far the page is on its way there, from 0 to 1
    float time = 0;    // makes the cursor blink
    glm::ivec2 screen{0}, mouse{0}; // in UI pixels
};
