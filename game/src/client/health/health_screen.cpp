#include "health_screen.h"
#include "client/settings/settings.h"
#include "shared/items.h"
#include "shared/work.h"
#include <algorithm>
#include <engine/platform/input.h>

// Sizes in UI pixels
static const glm::ivec2 bodySize(72, 144), bodyAt(Panel::side + 5, Panel::titleHeight + 6);
static const int listX = bodyAt.x + bodySize.x + 14, listWidth = 176, listY = Panel::titleHeight + 34, rowHeight = 30, mostRows = 5;
static const glm::ivec2 windowSize(listX + listWidth + Panel::side, listY + mostRows * rowHeight + Panel::bottom);

Rect HealthScreen::placeOf(PartId part) const { return {panel.position + bodyAt + typeOf(part).at, typeOf(part).size}; }
Rect HealthScreen::row(int number) const { return {panel.position + glm::ivec2(listX, listY + number * rowHeight), {listWidth, rowHeight}}; }

// Every frame, because items come and go while the menu is open.
void HealthScreen::makeLines(const entt::registry& registry, entt::entity player) {
    menu.lines.clear();
    tasks.clear();
    const PartId part = *menuPart;
    auto add = [&](const std::string& label, const Task& task, const std::string& problem) {
        tasks.push_back(task);
        menu.lines.push_back({label, int(tasks.size()) - 1, problem.empty(), problem.empty() ? std::vector<std::string>{} : std::vector{problem}});
    };
    if (registry.get<Health>(player).covers[int(part)].item >= 0) add("Take the bandage off", {Task::TakeOff, int(part)}, "");
    std::vector<ItemId> seen;
    for (entt::entity entity : usableItems(registry, player)) {
        const ItemId id = registry.get<Item>(entity).id;
        const ItemType& type = typeOf(id);
        if (!type.treatment || std::find(seen.begin(), seen.end(), id) != seen.end()) continue;
        seen.push_back(id);
        add(std::string(treatmentNames[type.treatment->kind]) + ": " + type.name, {Task::Treat, int(part), entity}, treatProblem(registry, player, *type.treatment, part));
    }
    if (menu.lines.empty()) add("Nothing to treat it with", {}, "A rag is enough for a simple bandage");
}

std::optional<Task> HealthScreen::update(const entt::registry& registry, entt::entity player, const Input& input, bool covered) {
    if (input.wasPressed(keyOf(Action::Health))) toggle();
    const Health* health = registry.try_get<Health>(player);
    if (!health || !panel.open) menuPart.reset();
    panel.update(input, windowSize, covered || hasMenu());
    pointed.reset();
    hurt.clear();
    if (!health || !panel.open) return {};
    for (int i = 0; i < partCount(); ++i) // the ones with a bandage too, so it can be taken off
        if (healthOf(*health, PartId(i)) < mostHealth || health->covers[i].item >= 0) hurt.push_back(PartId(i));
    std::stable_sort(hurt.begin(), hurt.end(), [&](PartId a, PartId b) { return healthOf(*health, a) < healthOf(*health, b); });

    const bool left = input.wasPressed(Key::MouseLeft), right = input.wasPressed(Key::MouseRight);
    if (menuPart) {
        makeLines(registry, player);
        menu.update(panel.mouse, panel.screen);
        if (!left && !right && !input.wasPressed(Key::Escape)) return {};
        const int picked = left ? menu.pick() : Menu::nothing;
        menuPart.reset();
        if (picked < 0 || tasks[picked].kind == Task::None) return {};
        return tasks[picked]; // also a gray one: the server says what is wrong
    }
    for (int i = 0; i < partCount(); ++i)
        if (panel.isOver(placeOf(PartId(i)))) pointed = PartId(i);
    for (int i = 0; i < std::min(int(hurt.size()), mostRows); ++i)
        if (panel.isOver(row(i))) pointed = hurt[i];
    if (pointed && (left || right)) {
        menuPart = pointed;
        menu.open(panel.mouse);
        makeLines(registry, player);
    }
    return {};
}

void HealthScreen::render(Ui& ui, const Health& health) const {
    if (!panel.open) return;
    panel.draw(ui, "Health");
    const glm::vec4 fine(0.86f, 0.88f, 0.66f, 1), ruined(0.80f, 0.22f, 0.17f, 1); // multiplied with the drawing, which is white
    for (int i = 0; i < partCount(); ++i) {
        const PartId part = PartId(i);
        const Rect place = placeOf(part);
        glm::vec4 color = glm::mix(ruined, fine, healthOf(health, part) / mostHealth);
        if (pointed == part || menuPart == part) color = glm::mix(color, glm::vec4(1), 0.5f);
        if (hasPicture(typeOf(part).sprite)) drawPicture(ui, typeOf(part).sprite, place.position, color);
        else ui.box(place.position, place.size, color);
        if (const Health::Cover& cover = health.covers[i]; cover.item >= 0) { // a strip around it
            const glm::ivec2 strip(place.size.x, 5), at = place.position + glm::ivec2(0, (place.size.y - strip.y) / 2);
            ui.box(at, strip, ink);
            ui.box(at + 1, strip - 2, cover.clean > 0 ? glm::vec4(1) : brownInk);
        }
    }

    const glm::ivec2 top = panel.position + glm::ivec2(listX, Panel::titleHeight + 2);
    drawText(ui, Font::Hand, top, "All together", ink);
    drawBar(ui, {top + glm::ivec2(0, 19), {listWidth, 8}}, health.whole / mostHealth, health.whole > 40 ? greenInk : redInk);
    if (hurt.empty()) drawText(ui, Font::Hand, row(0).position + glm::ivec2(0, 4), "You are not hurt.", softInk);
    for (int i = 0; i < std::min(int(hurt.size()), mostRows); ++i) {
        const Rect place = row(i);
        if (pointed == hurt[i]) ui.box(place.position, place.size, shadeColor);
        ui.box(place.position, {place.size.x, 1}, ruleColor);
        drawText(ui, Font::Hand, place.position + glm::ivec2(2, 0), typeOf(hurt[i]).name, ink);
        drawBar(ui, {place.position + glm::ivec2(listWidth - 54, 6), {52, 8}}, healthOf(health, hurt[i]) / mostHealth, redInk);
        std::string text;
        for (const Wound& wound : health.wounds)
            if (wound.part == hurt[i]) text += (text.empty() ? "" : ". ") + woundText(health, wound);
        if (const Health::Cover& cover = health.covers[int(hurt[i])]; !text.empty() && cover.item >= 0 && cover.clean <= 0) text = "Dirty bandage! " + text;
        ui.text(place.position + glm::ivec2(2, 20), fitText(text.empty() ? "Healed. The bandage can come off" : text, listWidth - 4), softInk);
    }

    if (menuPart) return menu.draw(ui);
    if (!pointed) return;
    std::vector<std::string> lines{typeOf(*pointed).name};
    for (const Wound& wound : health.wounds)
        if (wound.part == *pointed) lines.push_back(woundText(health, wound));
    if (const Health::Cover& cover = health.covers[int(*pointed)]; cover.item >= 0) lines.push_back(cover.clean > 0 ? "Clean bandage" : "Dirty bandage, change it");
    if (lines.size() == 1) lines.push_back("Nothing wrong with it");
    else lines.push_back("Click to take care of it");
    drawTooltip(ui, panel.mouse, panel.screen, lines);
}
