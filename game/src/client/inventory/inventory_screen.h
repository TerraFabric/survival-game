#pragma once
#include "shared/commands.h"
#include "shared/items.h"
#include <optional>
#include "client/ui/icons.h"
#include "client/ui/menu.h"
#include "client/ui/search_field.h"
#include "client/ui/style.h"
#include <entt/entt.hpp>
#include <string>
#include <vector>

class Input;

// Two small windows: what the player carries, and what is close by. Each shows one container at a time,
// and the icons at its side pick which. Items move by dragging or with the right mouse button.
// It only shows and asks: the rules are in items.h.
class InventoryScreen {
public:
    void toggle(); // opens both windows, or closes them
    // Covered: another window is in front of it at the mouse.
    // Returns what the player wants to do with an item, if anything. The server does it.
    // A Place has no position yet, because the player still has to choose it.
    std::optional<ItemAction> update(const entt::registry& registry, entt::entity player, const Input& input, float seconds, bool covered);
    void render(Ui& ui, const entt::registry& registry, entt::entity player) const;
    std::optional<Task> wantedTask() const { return task; } // after update(): what he wants to do with an item, if it is not an ItemAction
    bool letGoInWorld() const { return inWorld; } // was that action from dragging an item to a spot in the world?
    bool isOpen() const { return windows[0].open || windows[1].open; }
    void show(const entt::registry& registry, entt::entity player, entt::entity container); // opens both windows with this one in Nearby. Null is the ground
    void showMenu(const entt::registry& registry, entt::entity player, entt::entity item); // at the mouse, also without the windows
    entt::entity itemOfMenu() const { return menuItem; } // null when there is no menu
    void say(const std::string& text, glm::vec4 color = redInk); // a short message at the bottom of the screen
    bool hasMouse() const { return mouseTaken; } // is the mouse over a window, or busy with something of it?
    entt::entity itemUnderMouse(const entt::registry& registry) const;
    SearchField& searchOf(int window) { return windows[window].search; } // 0 or 1

private:
    enum Side { Carried, Nearby };
    struct Window {
        bool open = false;
        glm::ivec2 offset{0};   // from the middle of the top edge, so it keeps its place when the game's window is resized
        glm::ivec2 position{0}; // the same from the top left corner, and moved so that all of it is on the screen
        int scroll = 0;          // how many items are above the top
        entt::entity selected = entt::null;
        std::vector<entt::entity> containers; // null is the ground. This and the items are looked up every frame
        std::vector<entt::entity> items;      // inside the selected one, and fitting the search
        SearchField search{};
    };

    // One line of the right click menu.
    struct Option {
        std::string label;
        ItemAction::Kind action;
        entt::entity container;
        Room room; // a count of 0 makes it gray
        int count = 0; // how many each time, or 0 for all
        // Options of one group go together in a second menu, with a shorter label. A single one stays in the first menu.
        std::string group{}, inGroup{};
        std::vector<std::string> tip{};
        std::optional<Task> task{}; // to do this instead of the action
        int repeat = 0;  // 1 to make all of it. That option comes right after the one to make it once
    };

    // Where the parts are
    Rect whole(Side side) const; // with the tabs at its side
    Rect sheet(Side side) const; // without them
    Rect titleBar(Side side) const;
    Rect closeButton(Side side) const;
    Rect searchBox(Side side) const;
    Rect iconColumn(Side side) const;
    Rect icon(Side side, int number) const;
    Rect row(Side side, int line) const;

    // What is under the mouse
    bool isOver(Side side) const;
    int iconUnderMouse(Side side) const; // -1 for none

    void lookUp(const entt::registry& registry, entt::entity player);
    std::vector<entt::entity> itemsIn(const entt::registry& registry, entt::entity player, entt::entity container) const;
    void makeOptions(const entt::registry& registry, entt::entity player);
    void addTreatments(const entt::registry& registry, entt::entity player);
    void addLampOptions(const entt::registry& registry, entt::entity player, bool isFar);
    void addToolCare(const entt::registry& registry, entt::entity player, bool isFar);
    void addSplits(const entt::registry& registry);
    void addRecipes(const entt::registry& registry, entt::entity player, bool isFar);
    void findTarget(const entt::registry& registry, entt::entity player);
    void act(const Option& option, entt::entity item);
    void click(const entt::registry& registry);

    void drawTab(Ui& ui, const entt::registry& registry, Side side, int number) const;
    void drawWindow(Ui& ui, const entt::registry& registry, entt::entity player, Side side) const;
    std::vector<std::string> describe(const entt::registry& registry, entt::entity item) const;

    Window windows[2] = {{.offset = {-296, 10}}, {.offset = {4, 10}}};
    glm::ivec2 screen{0}, mouse{0}; // in UI pixels, like all positions here

    bool covered = false;
    bool mouseTaken = false;
    int moving = -1; // the window that is dragged by its title bar
    glm::ivec2 grabbed{0};

    entt::entity dragged = entt::null;
    glm::ivec2 dragStart{0};
    bool dragMoved = false; // or it is only a click
    bool hasTarget = false;
    Option target{};        // what letting go does
    bool inWorld = false;

    entt::entity menuItem = entt::null;
    std::vector<Option> options;
    int splitCount = 2; // how many to split off, which the wheel changes
    Menu menu; // the same, to show them

    std::optional<ItemAction> wanted; // what update() returns
    std::optional<Task> task;
    std::string message; // such as why the last thing didn't work
    glm::vec4 messageColor{1};
    float messageSeconds = 0;
};
