#include "skills_screen.h"
#include <engine/platform/input.h>
#include <format>

// Sizes in UI pixels
static const int width = 176, rowHeight = 24, side = 6;
static const int barWidth = width - 2 * side, cellWidth = barWidth / maxLevel;

Rect SkillsScreen::row(int number) const {
    return {panel.position + glm::ivec2(1, Panel::titleHeight + number * rowHeight), {width - 2, rowHeight}};
}

void SkillsScreen::update(const Input& input, bool covered) {
    if (input.wasPressed(Key::K)) toggle();
    panel.update(input, {width, Panel::titleHeight + skillCount() * rowHeight + 3}, covered);
}

static std::string progressText(const SkillType& type, const Skills::Skill& skill) {
    if (skill.level == maxLevel) return "This is the highest level.";
    return std::format("{:.0f} of {:.0f} experience to level {}", glm::floor(skill.experience), type.levels[skill.level], skill.level + 1);
}

void SkillsScreen::render(Ui& ui, const Skills& skills) const {
    if (!panel.open) return;
    panel.draw(ui, "Skills");

    int pointed = -1;
    for (int i = 0; i < skillCount(); ++i) {
        const SkillType& type = typeOf(SkillId(i));
        const Skills::Skill& skill = skills[SkillId(i)];
        Rect place = row(i);
        if (i % 2 == 1) ui.box(place.position, place.size, shadeColor);
        if (panel.isOver(place)) {
            ui.box(place.position, place.size, markColor);
            pointed = i;
        }
        glm::ivec2 start = place.position + glm::ivec2(side - 1, 4);
        ui.text(start, type.name, bright);
        drawTextRight(ui, start + glm::ivec2(barWidth, 0), std::format("Level {}", skill.level), skill.level > 0 ? yellow : dim);

        // One cell for each level. The next one fills up with the experience.
        for (int level = 0; level < maxLevel; ++level) {
            glm::ivec2 cell = start + glm::ivec2(level * cellWidth, 10);
            glm::ivec2 size(cellWidth - 2, 5);
            ui.box(cell, size, barColor);
            if (level < skill.level) ui.box(cell, size, yellow);
            else if (level == skill.level) ui.box(cell, {int(size.x * skill.experience / type.levels[level]), size.y}, green);
        }
    }
    if (pointed < 0) return;
    std::vector<std::string> lines = typeOf(SkillId(pointed)).about;
    lines.insert(lines.begin(), typeOf(SkillId(pointed)).name);
    lines.push_back(progressText(typeOf(SkillId(pointed)), skills[SkillId(pointed)]));
    drawTooltip(ui, panel.mouse, panel.screen, lines);
}
