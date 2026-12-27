#pragma once
#include "client/ui/menu.h"
#include "shared/commands.h"
#include <entt/entt.hpp>
#include <optional>

class Input;

// The menu of a right click on something built, or on a blueprint: everything that can be done with it.
class BuildingMenu {
public:
    void show(entt::entity newTarget, glm::ivec2 mouse) { target = newTarget, menu.position = mouse; }
    std::optional<Task> update(const entt::registry& registry, entt::entity player, const Input& input); // what he picked
    void render(Ui& ui) const;
    bool isOpen() const { return target != entt::null; }
    entt::entity thing() const { return target; } // what it is about, or null

private:
    void makeLines(const entt::registry& registry, entt::entity player);
    void add(const std::string& label, const Task& task, const std::string& problem, std::vector<std::string> tip = {});
    void addRecipes(const entt::registry& registry, entt::entity player, const std::vector<entt::entity>& usable, const std::string& station, bool isFar);

    entt::entity target = entt::null;
    Menu menu;
    std::vector<Task> tasks; // for each line
    glm::ivec2 screen{0}, mouse{0}; // in UI pixels
};
