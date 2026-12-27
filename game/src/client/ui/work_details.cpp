#include "work_details.h"
#include "icons.h"
#include <algorithm>
#include <format>

static const int lineHeight = 11;

void WorkDetails::title(const std::string& text) {
    ui.text(place, fitText(text, width), yellow);
    place.y += lineHeight;
}

void WorkDetails::head(const std::string& text) {
    if (place.y + lineHeight <= end) ui.text(place + glm::ivec2(0, 2), text, dim);
    place.y += lineHeight;
}

void WorkDetails::line(std::optional<ItemId> icon, const std::string& text, const std::string& right, glm::vec4 color) {
    if (place.y + lineHeight <= end) {
        if (icon) drawIcon(ui, *icon, place);
        int start = icon ? 14 : 4;
        ui.text(place + glm::ivec2(start, 2), fitText(text, width - start - Ui::textWidth(right) - 4), color);
        drawTextRight(ui, place + glm::ivec2(width, 2), right, color);
    }
    place.y += lineHeight;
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

void WorkDetails::tools(const entt::registry& registry, const std::vector<entt::entity>& usable, const Work& work) {
    if (work.tools.empty()) return;
    head("Tools");
    for (const std::string& use : work.tools) line({}, namesWith(use), "", hasTool(registry, usable, use) ? green : red);
}

void WorkDetails::skill(const entt::registry& registry, entt::entity player, const Work& work) {
    if (!work.skill) return;
    const Skills* skills = registry.try_get<Skills>(player);
    int level = skills ? (*skills)[*work.skill].level : 0;
    line({}, std::format("{} {}", typeOf(*work.skill).name, work.level), std::format("you: {}", level),
         hasLevel(registry, player, work) ? green : red);
}

void drawButton(Ui& ui, const Panel& panel, Rect place, const std::string& label, bool usable) {
    drawFrame(ui, place, barColor);
    if (usable && panel.isOver(place)) ui.box(place.position, place.size, markColor);
    ui.text(place.position + glm::ivec2((place.size.x - Ui::textWidth(label)) / 2, 4), label, usable ? bright : dim);
}

void drawTask(Ui& ui, glm::ivec2 place, int width, const std::string& name, const Task& task) {
    ui.text(place, fitText(name, width), bright);
    ui.box(place + glm::ivec2(0, 9), {width, 5}, barColor);
    ui.box(place + glm::ivec2(0, 9), {int(width * glm::clamp(task.time / glm::max(task.seconds, 0.01f), 0.0f, 1.0f)), 5}, yellow);
}

std::string experienceText(const Work& work) {
    return work.skill ? std::format("+{:.0f} {}", work.experience, typeOf(*work.skill).name) : "";
}
