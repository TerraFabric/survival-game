#pragma once
#include "client/ui/panel.h"
#include "client/ui/search_field.h"
#include "shared/commands.h"
#include "shared/crafting.h"
#include <entt/entt.hpp>
#include <optional>

// The window with the recipes that the player knows. From left to right: what to show, the recipes, and everything about the selected one.
// It only shows and asks: the rules are in crafting.h, and the server does it.
class CraftScreen {
public:
    CraftScreen();
    void toggle() { panel.open = !panel.open; }
    void show(const entt::registry& registry, entt::entity player, const std::string& station); // opens it, with only the recipes for this one

    // Returns the task that the player wants to start, or an empty one to stop, or nothing.
    std::optional<Task> update(const entt::registry& registry, entt::entity player, const Input& input, bool covered);
    void render(Ui& ui, const entt::registry& registry, entt::entity player) const;
    bool isOpen() const { return panel.open; }
    bool hasMouse() const { return panel.hasMouse(); }

    SearchField search;

private:
    // One line at the left: all recipes, a category, by hand, or a station.
    struct Filter {
        enum Kind { All, Category, ByHand, AtStation } kind;
        std::string label;
        std::string station;
        bool fits(const Recipe& recipe) const;
    };

    Rect searchBox() const;
    Rect filterRow(int line) const;
    Rect recipeRow(int line) const;
    Rect button() const;
    Rect allButton() const;
    void lookUp(const entt::registry& registry, entt::entity player); // which recipes to show
    void drawDetails(Ui& ui, const entt::registry& registry, entt::entity player, const std::vector<entt::entity>& usable) const;

    Panel panel{{210, 170}};
    std::vector<Filter> filters;
    int filter = 0;
    std::vector<int> shown; // numbers of the recipes that he knows and that fit the filter and the search
    int scroll = 0;         // how many of them are above the top
    int selected = 0;       // the number of a recipe
};
