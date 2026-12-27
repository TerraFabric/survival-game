#pragma once
#include "client/ui/menu.h"
#include "shared/commands.h"
#include <entt/entt.hpp>
#include <optional>

class Input;

// The menu of a right click on a station: everything the player can make there, and taking it apart.
class StationMenu {
public:
    void show(entt::entity newStation, glm::ivec2 mouse) { station = newStation, menu.position = mouse; }
    std::optional<Task> update(const entt::registry& registry, entt::entity player, const Input& input); // what he picked
    void render(Ui& ui) const;
    bool isOpen() const { return station != entt::null; }

private:
    void makeLines(const entt::registry& registry, entt::entity player);

    entt::entity station = entt::null;
    Menu menu;
    std::vector<Task> tasks; // for each line. A None does nothing
    glm::ivec2 screen{0}, mouse{0}; // in UI pixels
};
