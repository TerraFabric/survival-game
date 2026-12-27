#include "skills_screen.h"
#include <engine/platform/input.h>
#include <format>

// Sizes in UI pixels
static const int width = 176, titleHeight = 13, rowHeight = 24, side = 6;
static const int barWidth = width - 2 * side, cellWidth = barWidth / maxLevel;

Rect SkillsScreen::whole() const { return {position, {width, titleHeight + skillCount() * rowHeight + 3}}; }
Rect SkillsScreen::titleBar() const { return {position, {width, titleHeight}}; }
Rect SkillsScreen::closeButton() const { return {position + glm::ivec2(width - titleHeight, 0), glm::ivec2(titleHeight)}; }
Rect SkillsScreen::row(int number) const { return {position + glm::ivec2(1, titleHeight + number * rowHeight), {width - 2, rowHeight}}; }

void SkillsScreen::update(const Input& input) {
    if (input.wasPressed(Key::K)) toggle();
    screen = Ui::size(input.windowSize());
    mouse = Ui::toUi(input.mouse(), input.windowSize());

    const glm::ivec2 most = screen - whole().size;
    moving = moving && open && input.isDown(Key::MouseLeft);
    if (moving) offset = glm::max(glm::min(mouse - grabbed, most), glm::ivec2(0));
    position = glm::max(glm::min(offset, most), glm::ivec2(0));

    mouseTaken = open && (moving || whole().has(mouse)); // before the click, because that can close it
    if (!mouseTaken || !input.wasPressed(Key::MouseLeft)) return;
    if (closeButton().has(mouse)) {
        open = false;
    } else if (titleBar().has(mouse)) {
        moving = true;
        grabbed = mouse - position;
    }
}

static std::string progressText(const SkillType& type, const Skills::Skill& skill) {
    if (skill.level == maxLevel) return "This is the highest level.";
    return std::format("{:.0f} of {:.0f} experience to level {}", glm::floor(skill.experience), type.levels[skill.level], skill.level + 1);
}

void SkillsScreen::render(Ui& ui, const Skills& skills) const {
    if (!open) return;
    drawFrame(ui, whole());
    drawFrame(ui, titleBar(), barColor);
    ui.text(position + glm::ivec2(5, 3), "Skills", bright);
    ui.text(closeButton().position + glm::ivec2(4, 3), "x", closeButton().has(mouse) ? red : dim);

    int pointed = -1;
    for (int i = 0; i < skillCount(); ++i) {
        const SkillType& type = typeOf(SkillId(i));
        const Skills::Skill& skill = skills[SkillId(i)];
        Rect place = row(i);
        if (i % 2 == 1) ui.box(place.position, place.size, shadeColor);
        if (mouseTaken && !moving && place.has(mouse)) {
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
    drawTooltip(ui, mouse, screen, lines);
}
