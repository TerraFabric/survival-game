#include "menu_scene.h"
#include "world_scene.h"
#include "shared/version.h"
#include <algorithm>
#include <engine/platform/input.h>
#include <engine/renderer/renderer.h>
#include <engine/scene/scene_manager.h>

// In UI pixels, from the corner of the book. The lines of its paper are 18 apart, and everything stands on one.
static const glm::ivec2 bookSize(481, 350);
static const int fieldX = 22, fieldsY = 212, fieldWidth = 204, textX = 70, buttonX = 260, buttonsY = 118, lineStep = 36;
static const char* const labels[] = {"Your name", "Address", "Password"};
static const size_t longest[] = {16, 60, 30}; // letters in each field. The server checks the name again
static const char* const buttons[] = {"Play alone", "Host a game", "Join a game", "Options", "Quit"};
static const char* const hints[] = {
    "No one else can join.",
    "Friends join with your address, UDP port 7777.",
    "Fill in the address of the host first.",
    "Graphics and keys.",
    "",
};

MenuScene::MenuScene(const GameOptions& options, const std::string& problem) : options(options), problem(problem) {}

// Right of the middle, to leave room for the map, but always completely on the screen.
glm::ivec2 MenuScene::book() const {
    glm::ivec2 room = screen - bookSize;
    return glm::max(glm::ivec2(std::min(room.x / 2 + 60, room.x - 8), room.y / 2), 0);
}
Rect MenuScene::fieldBox(int field) const { return {book() + glm::ivec2(fieldX, fieldsY + field * lineStep), {fieldWidth, 20}}; }
Rect MenuScene::button(int number) const { return {book() + glm::ivec2(buttonX, buttonsY + number * lineStep), {200, lineStep}}; }

std::string& MenuScene::textOf(int field) {
    return field == Name ? options.name : field == Address ? options.address : options.password;
}

void MenuScene::press(int button) {
    if (button == Quit) {
        scenes->quit();
        return;
    }
    if (button == ShowOptions) {
        optionsScreen.toggle();
        return;
    }
    if (button == JoinIt && options.address.empty()) {
        problem = "Type the address of the host first.";
        active = Address;
        return;
    }
    const GameOptions::Mode modes[] = {GameOptions::Alone, GameOptions::HostGame, GameOptions::JoinGame};
    options.mode = modes[button];
    scenes->change(std::make_unique<WorldScene>(options));
}

void MenuScene::update(const Input& input, float seconds) {
    screen = Ui::size(input.windowSize());
    mouse = Ui::toUi(input.mouse(), input.windowSize());
    time += seconds;

    if (optionsScreen.isOpen()) { // the menu behind it waits
        mouse = glm::ivec2(-1);
        const bool close = input.wasPressed(Key::Escape) && !optionsScreen.isWaitingForKey();
        optionsScreen.update(input, scenes->graphics);
        if (close) optionsScreen.toggle();
        return;
    }

    for (char letter : input.typed()) {
        std::string& text = textOf(active);
        bool known = letter >= ' ' && letter <= '~'; // what our font has
        if (active == Address && letter == ' ') known = false; // easy to copy along by accident
        if (letter == '\b' && !text.empty()) text.pop_back();
        else if (known && text.size() < longest[active]) text += letter;
        time = 0; // keep the cursor visible while typing
    }
    if (input.wasPressed(Key::Tab)) active = (active + 1) % fieldCount;
    if (input.wasPressed(Key::MouseLeft)) {
        for (int i = 0; i < fieldCount; ++i)
            if (fieldBox(i).has(mouse)) active = i;
        for (int i = 0; i < buttonCount; ++i)
            if (button(i).has(mouse)) {
                press(i);
                return;
            }
    }
    if (input.wasPressed(Key::Enter) && active != Name) press(JoinIt);
}

static void drawWithShadow(Ui& ui, const std::string& name, glm::ivec2 position, glm::ivec2 offset) {
    drawPicture(ui, name, position + offset, {0, 0, 0, 0.5f});
    drawPicture(ui, name, position);
}

void MenuScene::render(Renderer& renderer) {
    Ui& ui = renderer.ui;
    const glm::ivec2 place = book();
    drawFilled(ui, "menu_desk", {{0, 0}, screen});
    drawWithShadow(ui, "menu_map", place + glm::ivec2(-230, 200), {4, 6});
    drawWithShadow(ui, "menu_pencil", place + glm::ivec2(-110, 20), {4, 5});
    drawWithShadow(ui, "menu_book", place, {5, 7});
    drawWithShadow(ui, "menu_photo", place + glm::ivec2(18, 24), {3, 4});
    drawPicture(ui, "tape1", place + glm::ivec2(98, 20));
    drawText(ui, Font::Title, place + glm::ivec2(260, 14), "Survival", ink);
    drawText(ui, Font::Title, place + glm::ivec2(302, 52), "game", ink);

    for (int i = 0; i < fieldCount; ++i) {
        const Rect box = fieldBox(i);
        const int room = fieldWidth - textX;
        drawText(ui, Font::Hand, box.position, labels[i], softInk);
        std::string text = i == Password ? std::string(options.password.size(), '*') : textOf(i);
        while (textWidth(Font::Hand, text) > room - 4) text.erase(0, 1); // show the end of a long one
        const glm::ivec2 start = box.position + glm::ivec2(textX, 0);
        drawText(ui, Font::Hand, start, text, ink);
        if (i != active) continue;
        drawFilled(ui, "underline", {start + glm::ivec2(-3, 18), {room, 3}});
        if (glm::fract(time) < 0.5f) ui.box(start + glm::ivec2(textWidth(Font::Hand, text) + 1, 4), {1, 13}, ink);
    }

    std::string hint = "The password is only for hosting and joining.";
    for (int i = 0; i < buttonCount; ++i) {
        const Rect box = button(i);
        drawText(ui, Font::HandBig, box.position + glm::ivec2(12, 0), buttons[i], ink);
        if (!box.has(mouse)) continue;
        drawRing(ui, box.position + glm::ivec2(12, 0), textWidth(Font::HandBig, buttons[i]), 38);
        hint = hints[i];
    }

    // On the desk, around the book
    ui.text({place.x + (bookSize.x - Ui::textWidth(hint)) / 2, place.y + bookSize.y + 11}, hint, dim);
    if (!problem.empty()) {
        const int width = std::min(textWidth(Font::Hand, problem) + 24, screen.x - 8);
        const Rect note{{glm::clamp(place.x + (bookSize.x - width) / 2, 4, std::max(4, screen.x - width - 4)), std::max(place.y - 20, 2)}, {width, 26}};
        drawLabel(ui, note);
        drawText(ui, Font::Hand, note.position + glm::ivec2(12, 3), fitText(problem, width - 20, Font::Hand), redInk);
    }
    drawTextRight(ui, screen - glm::ivec2(6, 12), "version " + gameVersion(), dim);
    optionsScreen.render(ui, scenes->graphics);
}
