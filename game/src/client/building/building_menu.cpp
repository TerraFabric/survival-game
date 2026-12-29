#include "building_menu.h"
#include "client/crafting/recipe_text.h"
#include "shared/building.h"
#include "shared/clothes.h"
#include "shared/day.h"
#include "shared/knowledge.h"
#include "shared/lamps.h"
#include "shared/tool_care.h"
#include <algorithm>
#include <engine/platform/input.h>
#include <format>

static bool anyPossible(const std::vector<Menu::Line>& lines) {
    return std::any_of(lines.begin(), lines.end(), [](const Menu::Line& line) { return line.possible; });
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
    first.possible = anyPossible(first.more);
    return first;
}

// What he knows how to make at this station.
Menu::Line BuildingMenu::recipeLines(const entt::registry& registry, entt::entity player, const std::vector<entt::entity>& usable,
                                     const std::string& station, bool isFar) {
    Menu::Line first{"Make"};
    for (int i = 0; i < int(allRecipes().size()); ++i) {
        const Recipe& recipe = allRecipes()[i];
        if (recipe.station != station || !knows(registry, player, recipe)) continue;
        Menu::Line made = line(recipe.name, {Task::Craft, i, target}, recipeProblem(registry, player, usable, recipe, isFar), recipeTip(recipe));
        const int times = timesPossible(registry, usable, recipe);
        if (made.possible && (isFar || times > 1))
            made.more = {{"One", made.number}, line(isFar ? "All" : allText(times), {Task::Craft, i, target, 1}, "")};
        first.more.push_back(made);
    }
    if (first.more.empty()) return line("Make", {Task::Approach, 0, target}, "You don't know anything to make here yet");
    first.possible = anyPossible(first.more);
    return first;
}

// The blades that he carries, to sharpen here.
Menu::Line BuildingMenu::sharpenLines(const entt::registry& registry, entt::entity player, const std::vector<entt::entity>& usable, bool isFar) {
    Menu::Line first{"Sharpen"};
    const std::vector<SharpeningWay> ways = sharpeningWays();
    const auto way = std::find_if(ways.begin(), ways.end(), [&](const SharpeningWay& other) { return other.building == registry.get<Building>(target).id; });
    for (entt::entity item : usable) {
        const ItemType& type = registry.get<Item>(item).type();
        if (type.sharpness == 0 || !registry.all_of<Durability>(item) || !isCarried(registry, player, item)) continue;
        first.more.push_back(line(type.name, {Task::Sharpen, int(way - ways.begin()), item}, isFar ? "" : sharpenProblem(registry, player, usable, item, *way),
                                  conditionTexts(registry, item)));
    }
    if (first.more.empty()) return line("Sharpen", {Task::Approach, 0, target}, "You don't carry a blade");
    first.possible = anyPossible(first.more);
    return first;
}

// The dirty clothes that he wears or carries, to wash here.
Menu::Line BuildingMenu::washLines(const entt::registry& registry, entt::entity player, bool isFar) {
    Menu::Line first{"Wash"};
    for (auto [item, clothing] : registry.view<const Clothing>().each()) {
        if ((clothing.dirt <= 0 && clothing.blood <= 0) || !isCarried(registry, player, item)) continue;
        first.more.push_back(line(registry.get<Item>(item).type().name, {Task::Wash, 0, item}, isFar ? "" : washProblem(registry, player, item), clothingTexts(registry, item)));
    }
    if (first.more.empty()) return line("Wash", {Task::Approach, 0, target}, "You don't carry dirty clothes");
    first.possible = anyPossible(first.more);
    return first;
}

void BuildingMenu::addLampLines(const entt::registry& registry, entt::entity player, const std::vector<entt::entity>& usable, bool isFar) {
    const LampType* type = lampTypeOf(registry, target);
    if (!type || type->minutes == 0 || !registry.all_of<Lamp>(target)) return;
    const bool light = !registry.get<Lamp>(target).on;
    menu.lines.push_back(line(light ? "Light" : "Put out", {Task::Light, light, target}, isFar ? "" : lightProblem(registry, player, usable, target, light), {lampText(registry, target)}));
    Menu::Line fuels{"Add fuel"};
    for (int i = 0; i < int(type->fuels.size()); ++i)
        fuels.more.push_back(line(typeOf(findItem(type->fuels[i].item)).name, {Task::Fuel, i, target}, isFar ? "" : fuelProblem(registry, player, usable, target, i),
                                  {std::format("Burns {:g} minutes", type->fuels[i].minutes)}));
    fuels.possible = anyPossible(fuels.more);
    if (!fuels.more.empty()) menu.lines.push_back(fuels);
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
    if (!type.station.empty()) menu.lines.push_back(recipeLines(registry, player, usable, type.station, isFar));
    if (type.washes > 0) menu.lines.push_back(washLines(registry, player, isFar));
    if (type.sharpens) menu.lines.push_back(sharpenLines(registry, player, usable, isFar));
    if (registry.all_of<Container>(target) || !type.station.empty()) menu.lines.push_back(line("Open", {Task::Approach, 0, target}, ""));
    if (canOpen(registry, target)) {
        const bool open = !::isOpen(registry, target);
        menu.lines.push_back(line(std::string(open ? "Open" : "Close") + (type.door ? " the door" : " the window"), {Task::Open, open, target}, isFar ? "" : openProblem(registry, player, target)));
    }
    if (const Glass* glass = registry.try_get<Glass>(target); glass && glass->isInTheWay())
        menu.lines.push_back(line("Break the glass", {Task::BreakGlass, 0, target}, "", {"Bare hands can get cut, a weapon keeps them safe"}));
    addLampLines(registry, player, usable, isFar);
    if (type.bed) menu.lines.push_back(line("Sleep", {Task::Sleep, 0, target}, isFar ? "" : sleepProblem(registry, player, target), {"Until you are no longer tired", "Time goes by quickly when everyone sleeps"}));
    std::vector<Work::Part> back;
    for (const Work::Part& part : type.materials)
        if (part.count / 2 > 0) back.push_back({part.item, part.count / 2});
    menu.lines.push_back(line("Take apart", {Task::TakeApart, 0, target}, isFar ? "" : takeApartProblem(registry, player, usable, target),
                              {back.empty() ? "Gives nothing back" : "Gives back " + partsText(back), std::format("{:g} seconds", takeApartSeconds(type))}));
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
