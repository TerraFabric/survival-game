#pragma once
#include "client/ui/panel.h"
#include "client/ui/search_field.h"
#include "shared/building.h"
#include <entt/entt.hpp>
#include <optional>
#include <vector>

// The window with everything that the player knows how to build, and what the selected one needs.
class BuildScreen {
public:
    void toggle() { panel.open = !panel.open; }

    // Returns the building that the player wants to place.
    std::optional<BuildingId> update(const entt::registry& registry, entt::entity player, const Input& input, bool covered);
    void render(Ui& ui, const entt::registry& registry, entt::entity player) const;
    bool isOpen() const { return panel.open; }
    bool hasMouse() const { return panel.hasMouse(); }

    SearchField search;

private:
    struct Row {
        std::string category; // a title, or empty for a building
        BuildingId id{};
    };

    Rect searchBox() const;
    Rect listRow(int line) const;
    Rect button() const;
    void lookUp(const entt::registry& registry, entt::entity player); // which rows to show

    Panel panel{{60, 120}};
    std::vector<Row> rows;
    int scroll = 0; // how many rows are above the top
    BuildingId selected{};
};
