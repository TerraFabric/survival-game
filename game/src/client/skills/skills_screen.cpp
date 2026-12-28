#include "skills_screen.h"
#include "client/settings/settings.h"
#include <algorithm>
#include <engine/platform/input.h>
#include <format>

// Sizes in UI pixels
static const int columnWidth = 158, gap = 10, rowHeight = 18, headHeight = 13, cellWidth = 9;

// The groups come from the skills, so a new one shows up by itself.
SkillsScreen::SkillsScreen() {
    for (int i = 0; i < skillCount(); ++i) {
        const std::string& group = typeOf(SkillId(i)).group;
        auto column = std::find_if(columns.begin(), columns.end(), [&](const Column& other) { return other.group == group; });
        if (column == columns.end()) column = columns.insert(columns.end(), Column{group, {}});
        column->skills.push_back(SkillId(i));
    }
    size_t longest = 0;
    for (const Column& column : columns) longest = std::max(longest, column.skills.size());
    size.x = 2 * Panel::side + int(columns.size()) * (columnWidth + gap) - gap;
    size.y = Panel::titleHeight + headHeight + int(longest) * rowHeight + Panel::bottom;
}

Rect SkillsScreen::row(int column, int line) const {
    return {panel.position + glm::ivec2(Panel::side + column * (columnWidth + gap), Panel::titleHeight + headHeight + line * rowHeight), {columnWidth, rowHeight}};
}

void SkillsScreen::update(const Input& input, bool covered) {
    if (input.wasPressed(keyOf(Action::Skills))) toggle();
    panel.update(input, size, covered);
}

static std::string progressText(const Skills::Skill& skill) {
    if (skill.level == maxLevel) return std::format("Level {}, the highest.", maxLevel);
    return std::format("Level {}. {:.0f} of {:.0f} experience to the next", skill.level, glm::floor(skill.experience), levelExperience[skill.level]);
}

void SkillsScreen::render(Ui& ui, const Skills& skills) const {
    if (!panel.open) return;
    panel.draw(ui, "Skills");

    std::vector<std::string> pointed; // what to tell about the one under the mouse
    for (int column = 0; column < int(columns.size()); ++column) {
        ui.text(row(column, 0).position - glm::ivec2(-3, headHeight - 4), columns[column].group, softInk);
        for (int line = 0; line < int(columns[column].skills.size()); ++line) {
            const SkillId id = columns[column].skills[line];
            const Skills::Skill& skill = skills[id];
            const Rect place = row(column, line);
            if (panel.isOver(place)) {
                ui.box(place.position, place.size, shadeColor);
                pointed = typeOf(id).about;
                pointed.insert(pointed.begin(), typeOf(id).name);
                pointed.push_back(progressText(skill));
            }
            ui.box(place.position + glm::ivec2(0, rowHeight - 1), {columnWidth, 1}, ruleColor);
            const int cells = columnWidth - 3 - maxLevel * cellWidth; // where they start
            drawText(ui, Font::Hand, place.position + glm::ivec2(3, -1), fitText(typeOf(id).name, cells - 6, Font::Hand), skill.level > 0 ? ink : softInk);

            // One cell for each level. The next one fills up with the experience.
            for (int level = 0; level < maxLevel; ++level) {
                const float part = level < skill.level ? 1.0f : level > skill.level ? 0.0f : skill.experience / levelExperience[level];
                drawBar(ui, {place.position + glm::ivec2(cells + level * cellWidth, 5), {cellWidth - 1, 8}}, part, level < skill.level ? redInk : greenInk);
            }
        }
    }
    if (!pointed.empty()) drawTooltip(ui, panel.mouse, panel.screen, pointed);
}
