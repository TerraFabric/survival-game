#include "profession_screen.h"
#include "client/ui/style.h"
#include "client/ui/work_details.h"
#include <engine/platform/input.h>
#include <format>

// Sizes in UI pixels
static const int side = 14, top = 30, listWidth = 120, detailWidth = 212, rowHeight = 18;
static const std::string buttonText = "Start";

Rect ProfessionScreen::sheet() const {
    const glm::ivec2 size(2 * side + listWidth + 10 + detailWidth, top + professionCount() * rowHeight + 10);
    return {(screen - size) / 2, size};
}
Rect ProfessionScreen::row(int number) const { return {sheet().position + glm::ivec2(side, top + number * rowHeight), {listWidth, rowHeight}}; }
Rect ProfessionScreen::button() const { return {sheet().position + sheet().size - glm::ivec2(side + 60, 32), {60, 20}}; }

std::optional<ProfessionId> ProfessionScreen::update(const Input& input, bool isCovered) {
    screen = Ui::size(input.windowSize());
    mouse = Ui::toUi(input.mouse(), input.windowSize());
    covered = isCovered;
    if (covered || !input.wasPressed(Key::MouseLeft)) return {};
    for (int i = 0; i < professionCount(); ++i)
        if (row(i).has(mouse)) selected = i;
    if (button().has(mouse)) return ProfessionId(selected);
    return {};
}

void ProfessionScreen::render(Ui& ui) const {
    ui.box({0, 0}, screen + 1, {0.02f, 0.02f, 0.03f, 0.6f});
    drawSheet(ui, sheet());
    drawTitle(ui, sheet().position + glm::ivec2(side, 5), "Who were you before?");
    for (int i = 0; i < professionCount(); ++i) {
        const Rect place = row(i);
        if (i == selected) ui.box(place.position, place.size, markColor);
        else if (!covered && place.has(mouse)) ui.box(place.position, place.size, shadeColor);
        drawText(ui, Font::Hand, place.position + glm::ivec2(5, -1), typeOf(ProfessionId(i)).name, ink);
    }
    const glm::ivec2 start = row(0).position + glm::ivec2(listWidth + 5, 0);
    ui.box(start, {1, professionCount() * rowHeight}, ruleColor);

    const ProfessionType& type = typeOf(ProfessionId(selected));
    WorkDetails details(ui, start + glm::ivec2(7, 3), detailWidth - 4, button().position.y);
    details.title(type.name);
    details.head(type.about);
    details.head("");
    details.head("You start with");
    for (const ProfessionType::Start& skill : type.skills) details.line({}, typeOf(skill.skill).name, std::format("Level {}", skill.level), greenInk);
    if (type.skills.empty()) details.line({}, "Nothing", "", redInk);
    details.head("");
    details.head("It is only a head start:");
    details.head("everyone can learn everything.");

    drawLabel(ui, button());
    const int width = textWidth(Font::Hand, buttonText);
    const glm::ivec2 text = button().position + glm::ivec2((button().size.x - width) / 2, 0);
    drawText(ui, Font::Hand, text, buttonText, ink);
    if (!covered && button().has(mouse)) drawRing(ui, text, width);
}
