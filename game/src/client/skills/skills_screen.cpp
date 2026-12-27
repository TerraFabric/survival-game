#include "skills_screen.h"
#include "client/settings/settings.h"
#include <engine/platform/input.h>
#include <format>

// Sizes in UI pixels
static const int width = 206, rowHeight = 30;
static const int barWidth = width - 2 * Panel::side - 6, cellWidth = barWidth / maxLevel;

Rect SkillsScreen::row(int number) const {
    return {panel.position + glm::ivec2(Panel::side, Panel::titleHeight + number * rowHeight), {width - 2 * Panel::side, rowHeight}};
}

void SkillsScreen::update(const Input& input, bool covered) {
    if (input.wasPressed(keyOf(Action::Skills))) toggle();
    panel.update(input, {width, Panel::titleHeight + skillCount() * rowHeight + Panel::bottom}, covered);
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
        if (panel.isOver(place)) {
            ui.box(place.position, place.size, shadeColor);
            pointed = i;
        }
        glm::ivec2 start = place.position + glm::ivec2(3, 0);
        drawText(ui, Font::Hand, start, type.name, ink);
        drawTextRight(ui, start + glm::ivec2(barWidth, 0), std::format("Level {}", skill.level), skill.level > 0 ? redInk : softInk, Font::Hand);
        if (i + 1 < skillCount()) ui.box(place.position + glm::ivec2(0, rowHeight - 1), {place.size.x, 1}, ruleColor);

        // One cell for each level. The next one fills up with the experience.
        for (int level = 0; level < maxLevel; ++level) {
            glm::ivec2 cell = start + glm::ivec2(level * cellWidth, 19);
            const float part = level < skill.level ? 1.0f : level > skill.level ? 0.0f : skill.experience / type.levels[level];
            drawBar(ui, {cell, {cellWidth - 2, 8}}, part, level < skill.level ? redInk : greenInk);
        }
    }
    if (pointed < 0) return;
    std::vector<std::string> lines = typeOf(SkillId(pointed)).about;
    lines.insert(lines.begin(), typeOf(SkillId(pointed)).name);
    lines.push_back(progressText(typeOf(SkillId(pointed)), skills[SkillId(pointed)]));
    drawTooltip(ui, panel.mouse, panel.screen, lines);
}
