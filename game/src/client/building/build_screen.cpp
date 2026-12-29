#include "build_screen.h"
#include "client/settings/settings.h"
#include "client/ui/work_details.h"
#include "shared/knowledge.h"
#include <algorithm>
#include <engine/platform/input.h>
#include <format>

// Sizes in UI pixels
static const int listWidth = 126, detailWidth = 176, rowHeight = 18, visibleRows = 10, height = visibleRows * rowHeight;
static const int top = Panel::titleHeight + SearchField::height; // where the list starts
static const glm::ivec2 windowSize(2 * Panel::side + listWidth + detailWidth, top + height + Panel::bottom);

// What the search looks through.
static std::string describe(const BuildingType& type) {
    std::string all = type.name + " " + type.category;
    for (const Work::Part& part : type.materials) all += " " + typeOf(part.item).name;
    return all;
}

// The categories come from the buildings that he knows, so a new one shows up by itself.
void BuildScreen::lookUp(const entt::registry& registry, entt::entity player) {
    std::vector<BuildingId> known;
    for (int i = 0; i < buildingTypeCount(); ++i)
        if (knows(registry, player, typeOf(BuildingId(i))) && search.fits(describe(typeOf(BuildingId(i))))) known.push_back(BuildingId(i));
    if (!known.empty() && std::find(known.begin(), known.end(), selected) == known.end()) selected = known.front();

    rows.clear();
    for (BuildingId id : known) {
        const std::string& category = typeOf(id).category;
        if (std::any_of(rows.begin(), rows.end(), [&](const Row& row) { return row.category == category; })) continue;
        rows.push_back({category});
        for (BuildingId other : known)
            if (typeOf(other).category == category) rows.push_back({"", other});
    }
    scroll = std::clamp(scroll, 0, std::max(0, int(rows.size()) - visibleRows));
}

Rect BuildScreen::searchBox() const { return {panel.position + glm::ivec2(Panel::side, Panel::titleHeight), {listWidth, SearchField::height}}; }
Rect BuildScreen::listRow(int line) const {
    return {panel.position + glm::ivec2(Panel::side, top + line * rowHeight), {listWidth, rowHeight}};
}
Rect BuildScreen::button() const { return {panel.position + windowSize - glm::ivec2(Panel::side + 52, Panel::bottom + 20), {52, 18}}; }

std::optional<BuildingId> BuildScreen::update(const entt::registry& registry, entt::entity player, const Input& input, bool covered) {
    if (input.wasPressed(keyOf(Action::Building))) toggle();
    panel.update(input, windowSize, covered);
    if (!panel.open) {
        search.clear();
        return {};
    }
    search.update(input, searchBox(), panel.mouse, panel.hasMouse());
    lookUp(registry, player);
    if (!panel.hasMouse()) return {};

    scroll = std::clamp(scroll - int(input.wheel()), 0, std::max(0, int(rows.size()) - visibleRows));
    if (!input.wasPressed(Key::MouseLeft) || rows.empty()) return {};
    for (int line = 0; line < visibleRows && line + scroll < int(rows.size()); ++line)
        if (rows[line + scroll].category.empty() && panel.isOver(listRow(line))) selected = rows[line + scroll].id;
    if (!panel.isOver(button())) return {};
    panel.open = false; // out of the way, to see where it goes
    return selected;
}

void BuildScreen::render(Ui& ui, const entt::registry& registry, entt::entity player) const {
    if (!panel.open) return;
    panel.draw(ui, "Building");
    search.draw(ui, searchBox(), panel.mouse);
    if (rows.empty()) {
        ui.text(listRow(0).position + glm::ivec2(5, 3), search.isEmpty() ? "Nothing you know yet" : "Nothing found", softInk);
        return;
    }

    for (int line = 0; line < visibleRows && line + scroll < int(rows.size()); ++line) {
        const Row& row = rows[line + scroll];
        Rect place = listRow(line);
        ui.box(place.position + glm::ivec2(0, rowHeight - 1), {listWidth, 1}, ruleColor);
        if (!row.category.empty()) {
            ui.text(place.position + glm::ivec2(4, 7), fitText(row.category, listWidth - 10), softInk);
            continue;
        }
        if (row.id == selected) ui.box(place.position, place.size, markColor);
        else if (panel.isOver(place)) ui.box(place.position, place.size, shadeColor);
        drawText(ui, Font::Hand, place.position + glm::ivec2(12, -1), fitText(typeOf(row.id).name, listWidth - 20, Font::Hand), ink);
    }
    drawScroll(ui, {listRow(0).position, {listWidth, height}}, scroll, visibleRows, int(rows.size()));
    ui.box(listRow(0).position + glm::ivec2(listWidth, 0), {1, height}, ruleColor);

    const BuildingType& type = typeOf(selected);
    std::vector<entt::entity> usable = usableItems(registry, player);
    glm::ivec2 place = panel.position + glm::ivec2(Panel::side + listWidth + 8, Panel::titleHeight + 4);
    const int width = detailWidth - 8;
    WorkDetails details(ui, place, width, button().position.y - 13);
    details.title(type.name);
    if (!type.fits.empty()) details.line({}, "Goes into an opening in a wall", "", ink);
    if (type.vaultable) details.line({}, "You can jump over it", "", ink);
    if (type.holds > 0) details.line({}, std::format("Holds {:g} kg", type.holds), "", ink);
    if (!type.station.empty()) details.line({}, "A place to craft", "", ink);
    details.head("Materials, here / needed");
    for (const Work::Part& part : type.materials) {
        int have = countOf(registry, usable, part.item);
        details.line(part.item, typeOf(part.item).name, std::format("{} / {}", have, part.count), have >= part.count ? greenInk : redInk);
    }
    details.tools(registry, usable, type);
    if (type.skill) details.head("Skill");
    details.skill(registry, player, type);

    glm::ivec2 foot(place.x, button().position.y - 11);
    ui.text(foot, std::format("{:g} seconds", type.seconds), softInk);
    drawTextRight(ui, foot + glm::ivec2(width, 0), experienceText(type), softInk);
    drawButton(ui, panel, button(), "Place", true); // always, because the materials can come later
}
