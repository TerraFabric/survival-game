#pragma once
#include "client/ui/menu.h"
#include "client/ui/panel.h"
#include "shared/commands.h"
#include "shared/health.h"
#include <entt/entt.hpp>
#include <optional>

// A window with the body, colored by how each part is doing, and a list of the wounds.
// A click on a part opens a menu with everything that can be done for it.
class HealthScreen {
public:
    void toggle() { panel.open = !panel.open; }
    std::optional<Task> update(const entt::registry& registry, entt::entity player, const Input& input, bool covered); // what he picked
    void render(Ui& ui, const Health& health) const;
    bool isOpen() const { return panel.open; }
    bool hasMenu() const { return menuPart.has_value(); }
    bool hasMouse() const { return panel.hasMouse() || hasMenu(); }

private:
    Rect placeOf(PartId part) const; // in the picture of the body
    Rect row(int number) const;      // of the list
    void makeLines(const entt::registry& registry, entt::entity player);

    Panel panel{{36, 120}}; // next to the buttons
    std::vector<PartId> hurt; // what the list shows
    std::optional<PartId> pointed, menuPart;
    Menu menu;
    std::vector<Task> tasks; // the number of a line in the menu is its place in here
};
