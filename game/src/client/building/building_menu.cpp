#include "building_menu.h"
#include "shared/building.h"
#include "shared/crafting.h"
#include "shared/knowledge.h"
#include <engine/platform/input.h>

static std::string partsText(const std::vector<Work::Part>& parts) {
    std::string text;
    for (const Work::Part& part : parts) text += (text.empty() ? "" : ", ") + nameOf(Item{part.item, part.count});
    return text;
}

// With a problem, the line is gray and says why.
void BuildingMenu::add(const std::string& label, const Task& task, const std::string& problem, std::vector<std::string> tip) {
    if (!problem.empty()) tip.push_back(problem);
    menu.lines.push_back({label, problem.empty(), tip});
    tasks.push_back(task);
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
        add("Make " + recipe.name, {Task::Craft, i, target}, problem, tip);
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
        add("Add materials", {Task::Deliver, 0, target}, isFar ? "" : deliverProblem(registry, player, usable, target));
        add("Build", {Task::Build, 0, target}, isFar ? "" : buildProblem(registry, player, usable, target));
        add("Details", {Task::Approach, 0, target}, "");
        add("Cancel", {Task::Cancel, 0, target}, "", {"Gives back the materials in it"});
        return;
    }
    const BuildingType& type = typeOf(registry.get<Building>(target).id);
    if (!type.station.empty()) addRecipes(registry, player, usable, type.station, isFar);
    if (registry.all_of<Container>(target) || !type.station.empty()) add("Open", {Task::Approach, 0, target}, "");
    std::vector<Work::Part> back;
    for (const Work::Part& part : type.materials)
        if (part.count / 2 > 0) back.push_back({part.item, part.count / 2});
    add("Take apart", {Task::TakeApart, 0, target}, isFar ? "" : takeApartProblem(registry, player, usable, target),
        {back.empty() ? "Gives nothing back" : "Gives back " + partsText(back)});
}

std::optional<Task> BuildingMenu::update(const entt::registry& registry, entt::entity player, const Input& input) {
    if (!registry.valid(target) || !registry.any_of<Building, Blueprint>(target)) target = entt::null; // someone took it apart
    if (!isOpen()) return {};
    screen = Ui::size(input.windowSize());
    mouse = Ui::toUi(input.mouse(), input.windowSize());
    makeLines(registry, player);

    // Any click closes it.
    if (!input.wasPressed(Key::MouseLeft) && !input.wasPressed(Key::MouseRight) && !input.wasPressed(Key::Escape)) return {};
    target = entt::null;
    int line = input.wasPressed(Key::MouseLeft) ? menu.lineAt(mouse, screen) : -1;
    if (line < 0 || !menu.lines[line].possible) return {};
    return tasks[line];
}

void BuildingMenu::render(Ui& ui) const {
    if (isOpen()) menu.draw(ui, mouse, screen);
}
