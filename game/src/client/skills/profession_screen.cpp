#include "profession_screen.h"
#include "client/ui/style.h"
#include "client/ui/work_details.h"
#include "shared/message.h"
#include <algorithm>
#include <engine/platform/input.h>
#include <format>
#include <random>

// Sizes in UI pixels
static const int side = 14, top = 30, listWidth = 120, detailWidth = 190, rowHeight = 18, choicesTop = 88;
static const std::string startText = "Start", diceText = "Random";

static const char* const traitLabels[Appearance::count] = {"Skin", "Hair", "Color", "Beard"}; // in the order of Trait
static const Slot slots[NewSurvivor::most] = {Slot::Head, Slot::Torso, Slot::Legs, Slot::Feet};
static const char* const slotLabels[NewSurvivor::most] = {"Head", "Top", "Legs", "Feet"};
static const int choiceCount = Appearance::count + NewSurvivor::most;
static const int valueAt = 38; // in a row: the arrows and the value between them start here

Rect ProfessionScreen::sheet() const {
    const glm::ivec2 size(2 * side + listWidth + 10 + detailWidth, top + professionCount() * rowHeight + 10);
    return {{screen.x - size.x - 12, (screen.y - size.y) / 2}, size};
}
float ProfessionScreen::middleOfRest() const { return screen.x > 0 ? float(sheet().position.x) / 2 / float(screen.x) : 0.5f; }
Rect ProfessionScreen::row(int number) const { return {sheet().position + glm::ivec2(side, top + number * rowHeight), {listWidth, rowHeight}}; }
Rect ProfessionScreen::nameField() const { return {sheet().position + glm::ivec2(side + listWidth + 12 + valueAt, 6), {detailWidth - 2 - valueAt, 19}}; }
Rect ProfessionScreen::choiceRow(int number) const { return {row(0).position + glm::ivec2(listWidth + 12, choicesTop + number * rowHeight), {detailWidth - 2, rowHeight}}; }
Rect ProfessionScreen::button() const { return {sheet().position + sheet().size - glm::ivec2(side + 60, 28), {60, 20}}; }
Rect ProfessionScreen::diceButton() const { return {button().position - glm::ivec2(70, 0), {60, 20}}; }

std::vector<int> ProfessionScreen::clothesFor(Slot slot) const {
    std::vector<int> found{-1};
    for (int i = 0; i < itemTypeCount(); ++i)
        if (typeOf(ItemId(i)).wear == slot && canStartIn(survivor.profession, ItemId(i))) found.push_back(i);
    return found;
}

void ProfessionScreen::choose(ProfessionId profession) {
    survivor.profession = profession;
    for (int i = 0; i < NewSurvivor::most; ++i) {
        survivor.clothes[i] = -1;
        for (ItemId item : typeOf(profession).wears)
            if (typeOf(item).wear == slots[i]) survivor.clothes[i] = int(item);
    }
}

void ProfessionScreen::change(int number, int step) {
    if (number < Appearance::count) {
        const int count = int(choicesOf(Appearance::Trait(number)).size());
        int& choice = survivor.look.choice[number];
        choice = (choice + step + count) % count;
        return;
    }
    int& item = survivor.clothes[number - Appearance::count];
    const std::vector<int> choices = clothesFor(slots[number - Appearance::count]);
    const int count = int(choices.size()), now = int(std::find(choices.begin(), choices.end(), item) - choices.begin());
    item = choices[(now + step + count) % count];
}

void ProfessionScreen::throwDice() {
    static std::mt19937 dice(std::random_device{}());
    for (int i = 0; i < choiceCount; ++i) change(i, int(dice() % 100));
}

bool ProfessionScreen::update(const Input& input, bool isCovered) {
    screen = Ui::size(input.windowSize());
    mouse = Ui::toUi(input.mouse(), input.windowSize());
    covered = isCovered;
    if (!isReady) choose(survivor.profession);
    isReady = true;
    if (covered) return false;
    editor.type(input, name, {.longest = longestPlayerName});
    editor.point(input, name, nameField().position + glm::ivec2(3, -2), nameField().size.x - 6, mouse, nameField().has(mouse));
    if (!input.wasPressed(Key::MouseLeft)) return false;
    for (int i = 0; i < professionCount(); ++i)
        if (row(i).has(mouse) && i != int(survivor.profession)) choose(ProfessionId(i));
    for (int i = 0; i < choiceCount; ++i)
        if (const Rect place = choiceRow(i); place.has(mouse)) change(i, mouse.x < place.position.x + valueAt + (place.size.x - valueAt) / 2 ? -1 : 1); // the arrow on that side
    if (diceButton().has(mouse)) throwDice();
    return button().has(mouse);
}

void ProfessionScreen::render(Ui& ui) const {
    if (!isReady) return;
    drawSheet(ui, sheet());
    drawTitle(ui, sheet().position + glm::ivec2(side, 5), "Who are you?");
    const Rect field = nameField();
    ui.text(field.position + glm::ivec2(1 - valueAt, 5), "Name", softInk);
    drawFilled(ui, "underline", {field.position + glm::ivec2(0, 15), {field.size.x, 3}});
    editor.draw(ui, name, field.position + glm::ivec2(3, -2), field.size.x - 6, true);
    for (int i = 0; i < professionCount(); ++i) {
        const Rect place = row(i);
        if (i == int(survivor.profession)) ui.box(place.position, place.size, markColor);
        else if (!covered && place.has(mouse)) ui.box(place.position, place.size, shadeColor);
        drawText(ui, Font::Hand, place.position + glm::ivec2(5, -1), typeOf(ProfessionId(i)).name, ink);
    }
    const glm::ivec2 start = row(0).position + glm::ivec2(listWidth + 5, 0);
    ui.box(start, {1, professionCount() * rowHeight}, ruleColor);

    const ProfessionType& type = typeOf(survivor.profession);
    WorkDetails details(ui, start + glm::ivec2(7, 3), detailWidth - 4, choiceRow(0).position.y);
    details.title(type.name);
    details.head(type.about);
    details.head("You start with");
    for (const ProfessionType::Start& skill : type.skills) details.line({}, typeOf(skill.skill).name, std::format("Level {}", skill.level), greenInk);
    if (type.skills.empty()) details.line({}, "Nothing", "", redInk);

    for (int i = 0; i < choiceCount; ++i) {
        const Rect place = choiceRow(i);
        ui.box(place.position, {place.size.x, 1}, ruleColor);
        const bool isLook = i < Appearance::count, pointed = !covered && place.has(mouse);
        if (pointed) ui.box(place.position, place.size, shadeColor);
        ui.text(place.position + glm::ivec2(1, 6), isLook ? traitLabels[i] : slotLabels[i - Appearance::count], softInk);
        const int half = valueAt + (place.size.x - valueAt) / 2, right = place.size.x - 12;
        const bool pointsLeft = pointed && mouse.x < place.position.x + half;
        drawText(ui, Font::Hand, place.position + glm::ivec2(valueAt, -1), "<", pointsLeft ? redInk : ink);
        drawText(ui, Font::Hand, place.position + glm::ivec2(right, -1), ">", pointed && !pointsLeft ? redInk : ink);
        std::string value = "Nothing";
        if (isLook) {
            const AppearanceChoice& choice = ::chosen(survivor.look, Appearance::Trait(i));
            value = choice.name;
            if (i == Appearance::Skin || i == Appearance::HairColor) {
                ui.box(place.position + glm::ivec2(right - 16, 4), {12, 11}, ink);
                ui.box(place.position + glm::ivec2(right - 15, 5), {10, 9}, glm::vec4(choice.color, 1));
            }
        } else if (const int item = survivor.clothes[i - Appearance::count]; item >= 0) {
            value = typeOf(ItemId(item)).name;
        }
        value = fitText(value, right - valueAt - 30, Font::Hand);
        drawText(ui, Font::Hand, place.position + glm::ivec2(valueAt + 14, -1), value, ink);
    }

    for (const auto& [place, label] : {std::pair(button(), startText), std::pair(diceButton(), diceText)}) {
        drawLabel(ui, place);
        const int width = textWidth(Font::Hand, label);
        const glm::ivec2 text = place.position + glm::ivec2((place.size.x - width) / 2, 0);
        drawText(ui, Font::Hand, text, label, ink);
        if (!covered && place.has(mouse)) drawRing(ui, text, width);
    }
}
