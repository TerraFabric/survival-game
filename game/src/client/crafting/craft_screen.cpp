#include "craft_screen.h"
#include "client/ui/icons.h"
#include "shared/commands.h"
#include <algorithm>
#include <engine/platform/input.h>
#include <format>

// Sizes in UI pixels
static const int filterWidth = 74, listWidth = 112, detailWidth = 164;
static const int rowHeight = 12, visibleRows = 14;
static const glm::ivec2 windowSize(filterWidth + listWidth + detailWidth, Panel::titleHeight + visibleRows * rowHeight + 2);

bool CraftScreen::Filter::fits(const Recipe& recipe) const {
    if (kind == Category) return recipe.category == label;
    if (kind == ByHand) return !recipe.station;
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
    for (int i = 0; i < stationTypeCount(); ++i) filters.push_back({Filter::AtStation, typeOf(StationId(i)).name, StationId(i)});
    lookUp();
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

void CraftScreen::lookUp() {
    shown.clear();
    for (int i = 0; i < int(allRecipes().size()); ++i)
        if (filters[filter].fits(allRecipes()[i])) shown.push_back(i);
    if (!shown.empty() && std::find(shown.begin(), shown.end(), selected) == shown.end()) selected = shown.front();
    scroll = std::clamp(scroll, 0, std::max(0, int(shown.size()) - visibleRows));
}

void CraftScreen::show(StationId station) {
    panel.open = true;
    for (int i = 0; i < int(filters.size()); ++i)
        if (filters[i].kind == Filter::AtStation && filters[i].station == station) filter = i;
    scroll = 0;
    lookUp();
}

std::optional<int> CraftScreen::update(const entt::registry& registry, entt::entity player, const Input& input, bool covered) {
    if (input.wasPressed(Key::C)) toggle();
    panel.update(input, windowSize, covered);

    bool busy = registry.all_of<Crafting>(player);
    bool justClosed = wasOpen && !panel.open;
    wasOpen = panel.open;
    if (justClosed && busy) return stopCrafting;
    if (!panel.open || !panel.hasMouse()) return {};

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
            if (busy) return stopCrafting;
            if (canCraft(registry, player, usableItems(registry, player), allRecipes()[selected])) return selected;
        }
    }
    lookUp();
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

    drawDetails(ui, registry, player, usable);
}

// Such as "Axe or Saw", for everything that has this use.
static std::string namesWith(const std::string& use) {
    std::string names;
    for (int i = 0; i < itemTypeCount(); ++i) {
        const ItemType& type = typeOf(ItemId(i));
        if (std::find(type.uses.begin(), type.uses.end(), use) != type.uses.end()) names += (names.empty() ? "" : " or ") + type.name;
    }
    return names;
}

void CraftScreen::drawDetails(Ui& ui, const entt::registry& registry, entt::entity player, const std::vector<entt::entity>& usable) const {
    const Recipe& recipe = allRecipes()[selected];
    const int width = detailWidth - 12, lineHeight = 11;
    glm::ivec2 place = panel.position + glm::ivec2(filterWidth + listWidth + 6, Panel::titleHeight + 4);
    const int end = button().position.y - lineHeight - 4;

    // Each of these draws one line and moves down. When a recipe is too long for the window, the last ones are left out.
    auto head = [&](const std::string& text) {
        if (place.y + lineHeight <= end) ui.text(place + glm::ivec2(0, 2), text, dim);
        place.y += lineHeight;
    };
    auto line = [&](std::optional<ItemId> icon, const std::string& text, const std::string& right, glm::vec4 color) {
        if (place.y + lineHeight <= end) {
            if (icon) drawIcon(ui, *icon, place);
            int start = icon ? 14 : 4;
            ui.text(place + glm::ivec2(start, 2), fitText(text, width - start - Ui::textWidth(right) - 4), color);
            drawTextRight(ui, place + glm::ivec2(width, 2), right, color);
        }
        place.y += lineHeight;
    };

    ui.text(place, fitText(recipe.name, width), yellow);
    place.y += lineHeight;
    for (const Recipe::Part& part : recipe.makes) line(part.item, typeOf(part.item).name, std::format("x{}", part.count), bright);

    head("Uses up");
    for (const Recipe::Part& part : recipe.ingredients) {
        int have = countOf(registry, usable, part.item);
        line(part.item, typeOf(part.item).name, std::format("{} / {}", have, part.count), have >= part.count ? green : red);
    }
    if (!recipe.tools.empty()) head("Tools");
    for (const std::string& use : recipe.tools) line({}, namesWith(use), "", hasTool(registry, usable, use) ? green : red);

    head("Needs");
    if (recipe.station) line({}, typeOf(*recipe.station).name, "", stationInReach(registry, player, *recipe.station) ? green : red);
    else line({}, "Only your hands", "", green);
    if (recipe.skill) {
        const Skills* skills = registry.try_get<Skills>(player);
        int level = skills ? (*skills)[*recipe.skill].level : 0;
        line({}, std::format("{} {}", typeOf(*recipe.skill).name, recipe.level), std::format("you: {}", level),
             hasLevel(registry, player, recipe) ? green : red);
    }

    // At the bottom: how long it takes, or how far it is, and the button
    const Crafting* crafting = registry.try_get<Crafting>(player);
    glm::ivec2 foot(place.x, button().position.y);
    std::string gains = recipe.skill ? std::format("+{:.0f} {}", recipe.experience, typeOf(*recipe.skill).name) : "";
    ui.text(foot - glm::ivec2(0, 11), gains, dim);
    if (crafting) {
        const Recipe& current = allRecipes()[crafting->recipe];
        const int barWidth = width - 52;
        ui.text(foot, fitText(current.name, barWidth), bright);
        ui.box(foot + glm::ivec2(0, 9), {barWidth, 5}, barColor);
        ui.box(foot + glm::ivec2(0, 9), {int(barWidth * glm::min(crafting->time / current.seconds, 1.0f)), 5}, yellow);
    } else {
        ui.text(foot + glm::ivec2(0, 4), std::format("{:g} seconds", recipe.seconds), dim);
    }
    bool usableButton = crafting || canCraft(registry, player, usable, recipe);
    drawFrame(ui, button(), barColor);
    if (usableButton && panel.isOver(button())) ui.box(button().position, button().size, markColor);
    std::string label = crafting ? "Stop" : "Craft";
    ui.text(button().position + glm::ivec2((button().size.x - Ui::textWidth(label)) / 2, 4), label, usableButton ? bright : dim);
}
