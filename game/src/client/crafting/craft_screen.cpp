#include "craft_screen.h"
#include "client/ui/icons.h"
#include "client/ui/work_details.h"
#include "shared/building.h"
#include "shared/knowledge.h"
#include <algorithm>
#include <engine/platform/input.h>
#include <format>

// Sizes in UI pixels
static const int filterWidth = 74, listWidth = 112, detailWidth = 164;
static const int rowHeight = 12, visibleRows = 14;
static const glm::ivec2 windowSize(filterWidth + listWidth + detailWidth, Panel::titleHeight + visibleRows * rowHeight + 2);

bool CraftScreen::Filter::fits(const Recipe& recipe) const {
    if (kind == Category) return recipe.category == label;
    if (kind == ByHand) return recipe.station.empty();
    if (kind == AtStation) return recipe.station == station;
    return true;
}

// The filters come from the recipes, so a new category or station shows up by itself.
CraftScreen::CraftScreen() {
    filters.push_back({Filter::All, "All"});
    auto isNew = [&](const std::string& label) {
        return std::none_of(filters.begin(), filters.end(), [&](const Filter& other) { return other.label == label; });
    };
    for (const Recipe& recipe : allRecipes())
        if (isNew(recipe.category)) filters.push_back({Filter::Category, recipe.category});
    filters.push_back({Filter::ByHand, "By hand"});
    for (const Recipe& recipe : allRecipes())
        if (std::string name = stationName(recipe.station); !recipe.station.empty() && isNew(name))
            filters.push_back({Filter::AtStation, name, recipe.station});
}

Rect CraftScreen::filterRow(int line) const {
    return {panel.position + glm::ivec2(1, Panel::titleHeight + line * rowHeight), {filterWidth - 1, rowHeight}};
}
Rect CraftScreen::recipeRow(int line) const {
    return {panel.position + glm::ivec2(filterWidth, Panel::titleHeight + line * rowHeight), {listWidth, rowHeight}};
}
Rect CraftScreen::button() const {
    return {panel.position + glm::ivec2(windowSize.x - 52, windowSize.y - 20), {46, 14}};
}

void CraftScreen::lookUp(const entt::registry& registry, entt::entity player) {
    shown.clear();
    for (int i = 0; i < int(allRecipes().size()); ++i)
        if (filters[filter].fits(allRecipes()[i]) && knows(registry, player, allRecipes()[i])) shown.push_back(i);
    if (!shown.empty() && std::find(shown.begin(), shown.end(), selected) == shown.end()) selected = shown.front();
    scroll = std::clamp(scroll, 0, std::max(0, int(shown.size()) - visibleRows));
}

void CraftScreen::show(const entt::registry& registry, entt::entity player, const std::string& station) {
    panel.open = true;
    for (int i = 0; i < int(filters.size()); ++i)
        if (filters[i].kind == Filter::AtStation && filters[i].station == station) filter = i;
    scroll = 0;
    lookUp(registry, player);
}

std::optional<Task> CraftScreen::update(const entt::registry& registry, entt::entity player, const Input& input, bool covered) {
    if (input.wasPressed(Key::C)) toggle();
    panel.update(input, windowSize, covered);

    const Task* task = registry.try_get<Task>(player);
    bool busy = task && task->kind == Task::Craft;
    bool justClosed = wasOpen && !panel.open;
    wasOpen = panel.open;
    if (justClosed && busy) return Task{};
    if (!panel.open) return {};
    lookUp(registry, player); // he can have learned something
    if (!panel.hasMouse()) return {};

    scroll -= input.wheel();
    if (input.wasPressed(Key::MouseLeft)) {
        for (int i = 0; i < int(filters.size()); ++i)
            if (panel.isOver(filterRow(i))) {
                filter = i;
                scroll = 0;
            }
        for (int line = 0; line < visibleRows && line + scroll < int(shown.size()); ++line)
            if (line + scroll >= 0 && panel.isOver(recipeRow(line))) selected = shown[line + scroll];
        if (panel.isOver(button())) {
            if (busy) return Task{};
            if (!shown.empty() && canCraft(registry, player, usableItems(registry, player), allRecipes()[selected])) return Task{Task::Craft, selected};
        }
    }
    lookUp(registry, player);
    return {};
}

// --- Drawing

void CraftScreen::render(Ui& ui, const entt::registry& registry, entt::entity player) const {
    if (!panel.open) return;
    panel.draw(ui, "Crafting - " + filters[filter].label);

    for (int i = 0; i < int(filters.size()); ++i) {
        Rect place = filterRow(i);
        if (i == filter) ui.box(place.position, place.size, barColor);
        if (panel.isOver(place)) ui.box(place.position, place.size, markColor);
        if (filters[i].kind == Filter::ByHand) ui.box(place.position, {place.size.x, 1}, barColor); // from here on it is about where
        ui.text(place.position + glm::ivec2(5, 3), fitText(filters[i].label, filterWidth - 10), i == filter ? bright : dim);
    }

    std::vector<entt::entity> usable = usableItems(registry, player);
    for (int line = 0; line < visibleRows; ++line) {
        Rect place = recipeRow(line);
        if (line % 2 == 1) ui.box(place.position, place.size, shadeColor);
        if (line + scroll >= int(shown.size())) continue;
        int number = shown[line + scroll];
        const Recipe& recipe = allRecipes()[number];
        bool possible = canCraft(registry, player, usable, recipe);
        if (number == selected) {
            ui.box(place.position, place.size, barColor);
            ui.box(place.position, {2, rowHeight}, yellow);
        }
        if (panel.isOver(place)) ui.box(place.position, place.size, markColor);
        drawIcon(ui, recipe.makes.front().item, place.position + glm::ivec2(4, 1), possible ? 1.0f : 0.4f);
        ui.text(place.position + glm::ivec2(17, 3), fitText(recipe.name, listWidth - 24), possible ? bright : dim);
    }
    if (int count = int(shown.size()); count > visibleRows) { // how far the list is scrolled
        int height = visibleRows * rowHeight;
        ui.box(recipeRow(0).position + glm::ivec2(listWidth - 3, height * scroll / count), {2, height * visibleRows / count}, frameColor);
    }
    int height = visibleRows * rowHeight;
    ui.box(recipeRow(0).position - glm::ivec2(1, 0), {1, height}, barColor);
    ui.box(recipeRow(0).position + glm::ivec2(listWidth, 0), {1, height}, barColor);

    if (shown.empty()) ui.text(recipeRow(0).position + glm::ivec2(5, 3), "Nothing you know yet", dim);
    else drawDetails(ui, registry, player, usable);
}

void CraftScreen::drawDetails(Ui& ui, const entt::registry& registry, entt::entity player, const std::vector<entt::entity>& usable) const {
    const Recipe& recipe = allRecipes()[selected];
    const int width = detailWidth - 12;
    glm::ivec2 place = panel.position + glm::ivec2(filterWidth + listWidth + 6, Panel::titleHeight + 4);
    WorkDetails details(ui, place, width, button().position.y - 15);
    details.title(recipe.name);
    for (const Work::Part& part : recipe.makes) details.line(part.item, typeOf(part.item).name, std::format("x{}", part.count), bright);
    details.head("Uses up");
    for (const Work::Part& part : recipe.materials) {
        int have = countOf(registry, usable, part.item);
        details.line(part.item, typeOf(part.item).name, std::format("{} / {}", have, part.count), have >= part.count ? green : red);
    }
    details.tools(registry, usable, recipe);
    details.head("Needs");
    if (recipe.station.empty()) details.line({}, "Only your hands", "", green);
    else details.line({}, stationName(recipe.station), "", stationInReach(registry, player, recipe.station) ? green : red);
    details.skill(registry, player, recipe);

    // At the bottom: how long it takes, or how far it is, and the button
    const Task* task = registry.try_get<Task>(player);
    bool crafting = task && task->kind == Task::Craft;
    glm::ivec2 foot(place.x, button().position.y);
    ui.text(foot - glm::ivec2(0, 11), experienceText(recipe), dim);
    if (crafting) drawTask(ui, foot, width - 52, allRecipes()[task->recipe].name, *task);
    else ui.text(foot + glm::ivec2(0, 4), std::format("{:g} seconds", recipe.seconds), dim);
    drawButton(ui, panel, button(), crafting ? "Stop" : "Craft", crafting || canCraft(registry, player, usable, recipe));
}
