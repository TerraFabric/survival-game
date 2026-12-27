#pragma once
#include "client/ui/panel.h"
#include "shared/building.h"
#include <entt/entt.hpp>
#include <optional>
#include <vector>

// The window with everything that can be built, and what the selected one needs.
class BuildScreen {
public:
    BuildScreen();
    void toggle() { panel.open = !panel.open; }

    // Returns the building that the player wants to place.
    std::optional<BuildingId> update(const Input& input, bool covered);
    void render(Ui& ui, const entt::registry& registry, entt::entity player) const;
    bool isOpen() const { return panel.open; }
    bool hasMouse() const { return panel.hasMouse(); }

private:
    struct Row {
        std::string category; // a title, or empty for a building
        BuildingId id{};
    };

    Rect listRow(int line) const;
    Rect button() const;

    Panel panel{{60, 120}};
    std::vector<Row> rows;
    int scroll = 0; // how many rows are above the top
    BuildingId selected{};
};
