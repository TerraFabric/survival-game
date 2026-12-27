#include "build_screen.h"
#include "client/ui/work_details.h"
#include "shared/knowledge.h"
#include <algorithm>
#include <engine/platform/input.h>
#include <format>

// Sizes in UI pixels
static const int listWidth = 112, detailWidth = 164, rowHeight = 12, visibleRows = 14;
static const glm::ivec2 windowSize(listWidth + detailWidth, Panel::titleHeight + visibleRows * rowHeight + 2);

// The categories come from the buildings that he knows, so a new one shows up by itself.
void BuildScreen::lookUp(const entt::registry& registry, entt::entity player) {
    std::vector<BuildingId> known;
    for (int i = 0; i < buildingTypeCount(); ++i)
        if (knows(registry, player, typeOf(BuildingId(i)))) known.push_back(BuildingId(i));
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

Rect BuildScreen::listRow(int line) const {
    return {panel.position + glm::ivec2(1, Panel::titleHeight + line * rowHeight), {listWidth - 1, rowHeight}};
}
Rect BuildScreen::button() const { return {panel.position + windowSize - glm::ivec2(52, 20), {46, 14}}; }

std::optional<BuildingId> BuildScreen::update(const entt::registry& registry, entt::entity player, const Input& input, bool covered) {
    if (input.wasPressed(Key::B)) toggle();
    panel.update(input, windowSize, covered);
    if (!panel.open) return {};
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
    if (rows.empty()) {
        ui.text(listRow(0).position + glm::ivec2(5, 3), "Nothing you know yet", dim);
        return;
    }

    for (int line = 0; line < visibleRows && line + scroll < int(rows.size()); ++line) {
        const Row& row = rows[line + scroll];
        Rect place = listRow(line);
        if (!row.category.empty()) {
            ui.box(place.position, place.size, shadeColor);
            ui.text(place.position + glm::ivec2(5, 3), fitText(row.category, listWidth - 10), dim);
            continue;
        }
        if (row.id == selected) {
            ui.box(place.position, place.size, barColor);
            ui.box(place.position, {2, rowHeight}, yellow);
        }
        if (panel.isOver(place)) ui.box(place.position, place.size, markColor);
        ui.text(place.position + glm::ivec2(12, 3), fitText(typeOf(row.id).name, listWidth - 18), bright);
    }
    int height = visibleRows * rowHeight;
    if (int count = int(rows.size()); count > visibleRows) // how far the list is scrolled
        ui.box(listRow(0).position + glm::ivec2(listWidth - 4, height * scroll / count), {2, height * visibleRows / count}, frameColor);
    ui.box(listRow(0).position + glm::ivec2(listWidth - 1, 0), {1, height}, barColor);

    const BuildingType& type = typeOf(selected);
    std::vector<entt::entity> usable = usableItems(registry, player);
    glm::ivec2 place = panel.position + glm::ivec2(listWidth + 6, Panel::titleHeight + 4);
    const int width = detailWidth - 12;
    WorkDetails details(ui, place, width, button().position.y - 14);
    details.title(type.name);
    if (type.vaultable) details.line({}, "You can jump over it", "", bright);
    if (type.holds > 0) details.line({}, std::format("Holds {:g} kg", type.holds), "", bright);
    if (!type.station.empty()) details.line({}, "A place to craft", "", bright);
    details.head("Materials, here / needed");
    for (const Work::Part& part : type.materials) {
        int have = countOf(registry, usable, part.item);
        details.line(part.item, typeOf(part.item).name, std::format("{} / {}", have, part.count), have >= part.count ? green : red);
    }
    details.tools(registry, usable, type);
    if (type.skill) details.head("Skill");
    details.skill(registry, player, type);

    glm::ivec2 foot(place.x, button().position.y);
    ui.text(foot - glm::ivec2(0, 11), experienceText(type), dim);
    ui.text(foot + glm::ivec2(0, 4), std::format("{:g} seconds", type.seconds), dim);
    drawButton(ui, panel, button(), "Place", true); // always, because the materials can come later
}
