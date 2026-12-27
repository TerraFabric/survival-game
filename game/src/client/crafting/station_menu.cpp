#include "station_menu.h"
#include "shared/building.h"
#include "shared/crafting.h"
#include "shared/knowledge.h"
#include <engine/platform/input.h>

static std::string partsText(const std::vector<Work::Part>& parts) {
    std::string text;
    for (const Work::Part& part : parts) text += (text.empty() ? "" : ", ") + nameOf(Item{part.item, part.count});
    return text;
}

// Every frame, because materials come and go while the menu is open.
void StationMenu::makeLines(const entt::registry& registry, entt::entity player) {
    menu.lines.clear();
    tasks.clear();
    const std::string& kind = typeOf(registry.get<Building>(station).id).station;
    // From far away we don't know yet what will be in reach over there. The server finds out before he walks.
    const bool isFar = !isInReach(registry, player, station);
    std::vector<entt::entity> usable = usableItems(registry, player);
    for (int i = 0; i < int(allRecipes().size()); ++i) {
        const Recipe& recipe = allRecipes()[i];
        if (recipe.station != kind || !knows(registry, player, recipe)) continue;
        std::string problem;
        if (!isFar) problem = craftProblem(registry, player, usable, recipe);
        else if (!hasLevel(registry, player, recipe)) problem = "Your skill is too low";

        Menu::Line line{"Make " + recipe.name, problem.empty(), {"Uses " + partsText(recipe.materials)}};
        for (const std::string& use : recipe.tools) line.tip.push_back("Needs a tool for " + use);
        if (!problem.empty()) line.tip.push_back(problem);
        menu.lines.push_back(line);
        tasks.push_back({Task::Craft, i, station});
    }
    if (tasks.empty()) {
        menu.lines.push_back({"You know nothing to make here", false});
        tasks.push_back({});
    }
    std::string problem = isFar ? "" : takeApartProblem(registry, player, usable, station);
    menu.lines.push_back({"Take apart", problem.empty(), {problem.empty() ? "Gives back half of the materials" : problem}});
    tasks.push_back({Task::TakeApart, 0, station});
}

std::optional<Task> StationMenu::update(const entt::registry& registry, entt::entity player, const Input& input) {
    if (!registry.valid(station) || !registry.all_of<Building>(station)) station = entt::null; // someone took it apart
    if (!isOpen()) return {};
    screen = Ui::size(input.windowSize());
    mouse = Ui::toUi(input.mouse(), input.windowSize());
    makeLines(registry, player);

    // Any click closes it.
    if (!input.wasPressed(Key::MouseLeft) && !input.wasPressed(Key::MouseRight) && !input.wasPressed(Key::Escape)) return {};
    station = entt::null;
    int line = input.wasPressed(Key::MouseLeft) ? menu.lineAt(mouse, screen) : -1;
    if (line < 0 || !menu.lines[line].possible) return {};
    return tasks[line];
}

void StationMenu::render(Ui& ui) const {
    if (isOpen()) menu.draw(ui, mouse, screen);
}
