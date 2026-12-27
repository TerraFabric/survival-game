#include "building_menu.h"
#include "shared/building.h"
#include "shared/crafting.h"
#include "shared/knowledge.h"
#include <algorithm>
#include <engine/platform/input.h>
#include <format>

static std::string partsText(const std::vector<Work::Part>& parts) {
    std::string text;
    for (const Work::Part& part : parts) text += (text.empty() ? "" : ", ") + nameOf(Item{part.item, part.count});
    return text;
}

// With a problem, the line is gray and says why.
Menu::Line BuildingMenu::line(const std::string& label, const Task& task, const std::string& problem, std::vector<std::string> tip) {
    if (!problem.empty()) tip.push_back(problem);
    tasks.push_back(task);
    return {label, int(tasks.size()) - 1, problem.empty(), tip};
}

// First which material, or all of them.
Menu::Line BuildingMenu::materialLines(const entt::registry& registry, entt::entity player, const std::vector<entt::entity>& usable, bool isFar) {
    Menu::Line first{"Add materials"};
    auto problemOf = [&](int only) { return isFar ? "" : deliverProblem(registry, player, usable, target, only); };
    first.more.push_back(line("All I have", {Task::Deliver, Task::allMaterials, target}, problemOf(Task::allMaterials)));
    const Blueprint& blueprint = registry.get<Blueprint>(target);
    const std::vector<Work::Part>& materials = typeOf(blueprint.id).materials;
    for (int i = 0; i < int(materials.size()); ++i) {
        std::string label = std::format("{}, {} of {}", typeOf(materials[i].item).name, blueprint.delivered[i], materials[i].count);
        std::string here = std::format("{} close to you", countOf(registry, usable, materials[i].item));
        first.more.push_back(line(label, {Task::Deliver, i, target}, problemOf(i), {here}));
    }
    first.possible = std::any_of(first.more.begin(), first.more.end(), [](const Menu::Line& other) { return other.possible; });
    return first;
}

void BuildingMenu::addRecipes(const entt::registry& registry, entt::entity player, const std::vector<entt::entity>& usable,
                              const std::string& station, bool isFar) {
    for (int i = 0; i < int(allRecipes().size()); ++i) {
        const Recipe& recipe = allRecipes()[i];
        if (recipe.station != station || !knows(registry, player, recipe)) continue;
        std::string problem;
        if (!isFar) problem = craftProblem(registry, player, usable, recipe);
        else if (!hasLevel(registry, player, recipe)) problem = "Your skill is too low";
        std::vector<std::string> tip{"Uses " + partsText(recipe.materials)};
        for (const std::string& use : recipe.tools) tip.push_back("Needs a tool for " + use);
        menu.lines.push_back(line("Make " + recipe.name, {Task::Craft, i, target}, problem, tip));
    }
}

// Every frame, because materials come and go while the menu is open.
void BuildingMenu::makeLines(const entt::registry& registry, entt::entity player) {
    menu.lines.clear();
    tasks.clear();
    // From far away we don't know yet what will be in reach over there. The server finds out before he walks.
    const bool isFar = !isInReach(registry, player, target);
    const std::vector<entt::entity> usable = usableItems(registry, player);
    if (registry.all_of<Blueprint>(target)) {
        menu.lines.push_back(materialLines(registry, player, usable, isFar));
        menu.lines.push_back(line("Build", {Task::Build, 0, target}, isFar ? "" : buildProblem(registry, player, usable, target)));
        menu.lines.push_back(line("Details", {Task::Approach, 0, target}, ""));
        menu.lines.push_back(line("Cancel", {Task::Cancel, 0, target}, "", {"Gives back the materials in it"}));
        return;
    }
    const BuildingType& type = typeOf(registry.get<Building>(target).id);
    if (!type.station.empty()) addRecipes(registry, player, usable, type.station, isFar);
    if (registry.all_of<Container>(target) || !type.station.empty()) menu.lines.push_back(line("Open", {Task::Approach, 0, target}, ""));
    std::vector<Work::Part> back;
    for (const Work::Part& part : type.materials)
        if (part.count / 2 > 0) back.push_back({part.item, part.count / 2});
    menu.lines.push_back(line("Take apart", {Task::TakeApart, 0, target}, isFar ? "" : takeApartProblem(registry, player, usable, target),
                              {back.empty() ? "Gives nothing back" : "Gives back " + partsText(back)}));
}

std::optional<Task> BuildingMenu::update(const entt::registry& registry, entt::entity player, const Input& input) {
    if (!registry.valid(target) || !registry.any_of<Building, Blueprint>(target)) target = entt::null; // someone took it apart
    if (!isOpen()) return {};
    makeLines(registry, player);
    menu.update(Ui::toUi(input.mouse(), input.windowSize()), Ui::size(input.windowSize()));

    // Any click closes it, except on a line that only opens more.
    if (!input.wasPressed(Key::MouseLeft) && !input.wasPressed(Key::MouseRight) && !input.wasPressed(Key::Escape)) return {};
    int picked = input.wasPressed(Key::MouseLeft) ? menu.pick() : Menu::nothing;
    if (picked == Menu::opensMore) return {};
    target = entt::null;
    if (picked == Menu::nothing) return {};
    return tasks[picked]; // also a gray one: the server says what is wrong
}

void BuildingMenu::render(Ui& ui) const {
    if (isOpen()) menu.draw(ui);
}
