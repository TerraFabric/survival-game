#include "work_details.h"
#include "icons.h"
#include <algorithm>
#include <format>

static const int lineHeight = 11, iconLineHeight = 17;

void WorkDetails::title(const std::string& text) {
    drawText(ui, Font::Hand, place - glm::ivec2(0, 3), fitText(text, width, Font::Hand), ink);
    place.y += iconLineHeight;
}

void WorkDetails::head(const std::string& text) {
    if (place.y + lineHeight <= end) ui.text(place + glm::ivec2(0, 2), text, softInk);
    place.y += lineHeight;
}

void WorkDetails::line(std::optional<ItemId> icon, const std::string& text, const std::string& right, glm::vec4 color) {
    const int height = icon ? iconLineHeight : lineHeight;
    if (place.y + height <= end) {
        if (icon) drawIcon(ui, *icon, place);
        const int start = icon ? iconSize + 4 : 4, down = (height - 7) / 2;
        ui.text(place + glm::ivec2(start, down), fitText(text, width - start - Ui::textWidth(right) - 4), color);
        drawTextRight(ui, place + glm::ivec2(width, down), right, color);
    }
    place.y += height;
}

// Such as "Axe or Saw", for everything that has this use.
static std::string namesWith(const std::string& use) {
    std::string names;
    for (int i = 0; i < itemTypeCount(); ++i) {
        const ItemType& type = typeOf(ItemId(i));
        if (std::find(type.uses.begin(), type.uses.end(), use) != type.uses.end()) names += (names.empty() ? "" : " or ") + type.name;
    }
    return names.empty() ? use : names; // there may be no such item yet
}

void WorkDetails::tools(const entt::registry& registry, const std::vector<entt::entity>& usable, const Work& work) {
    if (work.tools.empty()) return;
    head("Tools");
    for (const std::string& use : work.tools) line({}, namesWith(use), "", hasTool(registry, usable, use) ? greenInk : redInk);
}

void WorkDetails::fasterWith(const std::string& use, bool hasOne) {
    head("Faster with");
    line({}, namesWith(use), "", hasOne ? greenInk : softInk); // not red, because it works without one too
}

void WorkDetails::skill(const entt::registry& registry, entt::entity player, const Work& work) {
    if (!work.skill) return;
    const Skills* skills = registry.try_get<Skills>(player);
    int level = skills ? (*skills)[*work.skill].level : 0;
    line({}, std::format("{} {}", typeOf(*work.skill).name, work.level), std::format("you: {}", level),
         hasLevel(registry, player, work) ? greenInk : redInk);
}

void drawButton(Ui& ui, const Panel& panel, Rect place, const std::string& label, bool usable) {
    drawLabel(ui, place);
    const int width = textWidth(Font::Hand, label);
    glm::ivec2 text = place.position + glm::ivec2((place.size.x - width) / 2, (place.size.y - 20) / 2);
    drawText(ui, Font::Hand, text, label, usable ? ink : softInk);
    if (usable && panel.isOver(place)) drawRing(ui, text, width);
}

std::string experienceText(const Work& work) {
    return work.skill ? std::format("+{:.0f} {}", work.experience, typeOf(*work.skill).name) : "";
}
