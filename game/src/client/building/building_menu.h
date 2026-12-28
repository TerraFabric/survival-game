#pragma once
#include "client/ui/menu.h"
#include "shared/commands.h"
#include <entt/entt.hpp>
#include <optional>

class Input;

// The menu of a right click on something built, or on a blueprint: everything that can be done with it.
class BuildingMenu {
public:
    void show(entt::entity newTarget, glm::ivec2 mouse) { target = newTarget, menu.lines.clear(), menu.open(mouse); }
    std::optional<Task> update(const entt::registry& registry, entt::entity player, const Input& input); // what he picked
    void render(Ui& ui) const;
    bool isOpen() const { return target != entt::null; }
    entt::entity thing() const { return target; } // what it is about, or null

private:
    void makeLines(const entt::registry& registry, entt::entity player);
    Menu::Line line(const std::string& label, const Task& task, const std::string& problem, std::vector<std::string> tip = {});
    Menu::Line materialLines(const entt::registry& registry, entt::entity player, const std::vector<entt::entity>& usable, bool isFar);
    Menu::Line washLines(const entt::registry& registry, entt::entity player, bool isFar);
    Menu::Line sharpenLines(const entt::registry& registry, entt::entity player, const std::vector<entt::entity>& usable, bool isFar);
    void addLampLines(const entt::registry& registry, entt::entity player, const std::vector<entt::entity>& usable, bool isFar);
    Menu::Line recipeLines(const entt::registry& registry, entt::entity player, const std::vector<entt::entity>& usable, const std::string& station, bool isFar);

    entt::entity target = entt::null;
    Menu menu;
    std::vector<Task> tasks; // the number of a line is its place in here
};
