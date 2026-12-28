#include "craft_screen.h"
#include "client/crafting/recipe_text.h"
#include "client/settings/settings.h"
#include "client/ui/icons.h"
#include "client/ui/work_details.h"
#include "shared/building.h"
#include "shared/knowledge.h"
#include <algorithm>
#include <engine/platform/input.h>
#include <format>

// Sizes in UI pixels
static const int filterWidth = 80, listWidth = 126, detailWidth = 176;
static const int filterHeight = 14, rowHeight = 18, visibleRows = 10, height = visibleRows * rowHeight;
static const int top = Panel::titleHeight + SearchField::height; // where the lists start
static const glm::ivec2 windowSize(2 * Panel::side + filterWidth + listWidth + detailWidth, top + height + Panel::bottom);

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

Rect CraftScreen::searchBox() const {
    return {panel.position + glm::ivec2(Panel::side, Panel::titleHeight), {filterWidth + listWidth, SearchField::height}};
}
Rect CraftScreen::filterRow(int line) const {
    return {panel.position + glm::ivec2(Panel::side, top + line * filterHeight), {filterWidth - 4, filterHeight}};
}
Rect CraftScreen::recipeRow(int line) const {
    return {panel.position + glm::ivec2(Panel::side + filterWidth, top + line * rowHeight), {listWidth, rowHeight}};
}
Rect CraftScreen::button() const {
    return {panel.position + windowSize - glm::ivec2(Panel::side + 52, Panel::bottom + 20), {52, 18}};
}
Rect CraftScreen::allButton() const {
    return {button().position - glm::ivec2(58, 0), {54, 18}};
}

// What the search looks through. With the materials too, so "nails" also finds what you can do with them.
static std::string describe(const Recipe& recipe) {
    std::string all = recipe.name + " " + recipe.category + " " + stationName(recipe.station);
    for (const Work::Part& part : recipe.makes) all += " " + typeOf(part.item).name;
    for (const Work::Part& part : recipe.materials) all += " " + typeOf(part.item).name;
    return all;
}

void CraftScreen::lookUp(const entt::registry& registry, entt::entity player) {
    shown.clear();
    for (int i = 0; i < int(allRecipes().size()); ++i) {
        const Recipe& recipe = allRecipes()[i];
        if (filters[filter].fits(recipe) && knows(registry, player, recipe) && search.fits(describe(recipe))) shown.push_back(i);
    }
    if (!shown.empty() && std::find(shown.begin(), shown.end(), selected) == shown.end()) selected = shown.front();
    scroll = std::clamp(scroll, 0, std::max(0, int(shown.size()) - visibleRows));
}

void CraftScreen::show(const entt::registry& registry, entt::entity player, const std::string& station) {
    panel.open = true;
    search.clear();
    for (int i = 0; i < int(filters.size()); ++i)
        if (filters[i].kind == Filter::AtStation && filters[i].station == station) filter = i;
    scroll = 0;
    lookUp(registry, player);
}

std::optional<Task> CraftScreen::update(const entt::registry& registry, entt::entity player, const Input& input, bool covered) {
    if (input.wasPressed(keyOf(Action::Crafting))) toggle();
    panel.update(input, windowSize, covered);

    if (!panel.open) {
        search.clear();
        return {};
    }
    search.update(input, searchBox(), panel.mouse, panel.hasMouse());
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
        // More clicks make more of it, one after the other.
        const bool all = panel.isOver(allButton());
        if ((all || panel.isOver(button())) && !shown.empty() && craftProblem(registry, player, usableItems(registry, player), allRecipes()[selected]).empty())
            return Task{Task::Craft, selected, entt::null, all ? 1 : 0};
    }
    lookUp(registry, player);
    return {};
}

// --- Drawing

void CraftScreen::render(Ui& ui, const entt::registry& registry, entt::entity player) const {
    if (!panel.open) return;
    panel.draw(ui, "Crafting - " + filters[filter].label);
    search.draw(ui, searchBox(), panel.mouse);

    for (int i = 0; i < int(filters.size()); ++i) {
        Rect place = filterRow(i);
        if (i == filter) ui.box(place.position, place.size, markColor);
        else if (panel.isOver(place)) ui.box(place.position, place.size, shadeColor);
        if (filters[i].kind == Filter::ByHand) ui.box(place.position, {place.size.x, 1}, ruleColor); // from here on it is about where
        ui.text(place.position + glm::ivec2(4, 4), fitText(filters[i].label, place.size.x - 8), i == filter ? ink : softInk);
    }

    std::vector<entt::entity> usable = usableItems(registry, player);
    for (int line = 0; line < visibleRows; ++line) {
        Rect place = recipeRow(line);
        ui.box(place.position + glm::ivec2(0, rowHeight - 1), {listWidth, 1}, ruleColor);
        if (line + scroll >= int(shown.size())) continue;
        int number = shown[line + scroll];
        const Recipe& recipe = allRecipes()[number];
        bool possible = craftProblem(registry, player, usable, recipe).empty();
        if (number == selected) ui.box(place.position, place.size, markColor);
        else if (panel.isOver(place)) ui.box(place.position, place.size, shadeColor);
        drawIcon(ui, recipe.makes.front().item, place.position + glm::ivec2(4, 1), possible ? 1.0f : 0.4f);
        drawText(ui, Font::Hand, place.position + glm::ivec2(24, -1), fitText(recipe.name, listWidth - 32, Font::Hand), possible ? ink : softInk);
    }
    drawScroll(ui, {recipeRow(0).position, {listWidth, height}}, scroll, visibleRows, int(shown.size()));
    ui.box(recipeRow(0).position - glm::ivec2(1, 0), {1, height}, ruleColor);
    ui.box(recipeRow(0).position + glm::ivec2(listWidth, 0), {1, height}, ruleColor);

    if (shown.empty()) ui.text(recipeRow(0).position + glm::ivec2(5, 3), search.isEmpty() ? "Nothing you know yet" : "Nothing found", softInk);
    else drawDetails(ui, registry, player, usable);
}

void CraftScreen::drawDetails(Ui& ui, const entt::registry& registry, entt::entity player, const std::vector<entt::entity>& usable) const {
    const Recipe& recipe = allRecipes()[selected];
    const int width = detailWidth - 8;
    glm::ivec2 place = panel.position + glm::ivec2(Panel::side + filterWidth + listWidth + 8, Panel::titleHeight + 4);
    WorkDetails details(ui, place, width, button().position.y - 13);
    details.title(recipe.name);
    for (const Work::Part& part : recipe.makes) details.line(part.item, typeOf(part.item).name, std::format("x{}", part.count), ink);
    details.head("Uses up");
    for (const Work::Part& part : recipe.materials) {
        int have = countOf(registry, usable, part.item);
        details.line(part.item, typeOf(part.item).name, std::format("{} / {}", have, part.count), have >= part.count ? greenInk : redInk);
    }
    details.tools(registry, usable, recipe);
    if (!recipe.fasterWith.empty()) details.fasterWith(recipe.fasterWith, fasterTool(registry, player, usable, recipe.fasterWith) != entt::null);
    details.head("Needs");
    if (recipe.station.empty()) details.line({}, "Only your hands", "", greenInk);
    else details.line({}, stationName(recipe.station), "", stationInReach(registry, player, recipe.station) ? greenInk : redInk);
    details.skill(registry, player, recipe);

    // At the bottom: how long it takes, and the buttons
    glm::ivec2 foot(place.x, button().position.y - 11);
    ui.text(foot, std::format("{:g} seconds", craftSeconds(registry, player, usable, recipe)), softInk);
    drawTextRight(ui, foot + glm::ivec2(width, 0), experienceText(recipe), softInk);
    const bool possible = craftProblem(registry, player, usable, recipe).empty();
    drawButton(ui, panel, button(), "Craft", possible);
    drawButton(ui, panel, allButton(), possible ? allText(timesPossible(registry, usable, recipe)) : "All", possible);
}
