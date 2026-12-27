#pragma once
#include "client/ui/panel.h"
#include "shared/building.h"
#include "shared/commands.h"
#include <entt/entt.hpp>
#include <optional>

// The window of one blueprint, to bring materials and build it.
class SiteScreen {
public:
    void show(entt::entity blueprint);

    // Returns what the player asks the server to do.
    std::optional<Task> update(const entt::registry& registry, entt::entity player, const Input& input, bool covered);
    void render(Ui& ui, const entt::registry& registry, entt::entity player) const;
    bool hasMouse() const { return panel.hasMouse(); }

private:
    Rect button(int number) const; // from the left

    Panel panel{{330, 120}};
    entt::entity target = entt::null;
};
