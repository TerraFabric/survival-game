#pragma once
#include "client/ui/panel.h"
#include "shared/building.h"
#include "shared/commands.h"
#include <entt/entt.hpp>
#include <optional>

// The window of one blueprint, to bring materials and build it, or of one finished building, to take it apart.
class SiteScreen {
public:
    void show(const entt::registry& registry, entt::entity newTarget);

    // What the player asks the server to do. At most one of the two.
    struct Request {
        std::optional<BuildAction> action;
        std::optional<Task> task;
    };
    Request update(const entt::registry& registry, entt::entity player, const Input& input, bool covered);
    void render(Ui& ui, const entt::registry& registry, entt::entity player) const;
    bool hasMouse() const { return panel.hasMouse(); }

private:
    Rect button(int number) const; // from the left
    bool isDoing(const entt::registry& registry, entt::entity player, Task::Kind kind) const; // this, with this target
    bool isBusy(const entt::registry& registry, entt::entity player) const; // working on this one

    Panel panel{{330, 120}};
    entt::entity target = entt::null;
    bool isBlueprint = false;
};
