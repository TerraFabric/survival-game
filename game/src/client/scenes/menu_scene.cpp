#include "menu_scene.h"
#include "world_scene.h"
#include "shared/version.h"
#include <engine/platform/input.h>
#include <engine/renderer/renderer.h>
#include <engine/scene/scene_manager.h>

static const int width = 270, left = 10, fieldX = 66;
static const int fieldsY = 30, buttonsY = 92;
static const char* const labels[] = {"Your name", "Address", "Password"};
static const size_t longest[] = {16, 60, 30}; // letters in each field. The server checks the name again
static const char* const buttons[] = {"Play alone", "Host a game", "Join a game", "Quit"};
static const char* const hints[] = {
    "No one else can join.",
    "Friends join with your address, UDP port 7777.",
    "Fill in the address of the host first.",
    "",
};

MenuScene::MenuScene(const GameOptions& options, const std::string& problem) : options(options), problem(problem) {}

Rect MenuScene::panel() const {
    glm::ivec2 size(width, 190);
    return {(screen - size) / 2, size};
}
Rect MenuScene::fieldBox(int field) const {
    return {panel().position + glm::ivec2(fieldX, fieldsY + field * 18), {width - fieldX - left, 14}};
}
Rect MenuScene::button(int number) const {
    return {panel().position + glm::ivec2(left, buttonsY + number * 19), {width - 2 * left, 16}};
}

std::string& MenuScene::textOf(int field) {
    return field == Name ? options.name : field == Address ? options.address : options.password;
}

void MenuScene::press(int button) {
    if (button == Quit) {
        scenes->quit();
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

void MenuScene::render(Renderer& renderer) {
    Ui& ui = renderer.ui;
    ui.box({0, 0}, screen, {0.09f, 0.12f, 0.13f, 1});
    glm::ivec2 place = panel().position;
    drawFrame(ui, panel());
    drawFrame(ui, {place, {width, 16}}, barColor);
    ui.text(place + glm::ivec2(left, 5), "Survival game", bright);
    drawTextRight(ui, place + glm::ivec2(width - left, 5), std::string("version ") + gameVersion, dim);

    for (int i = 0; i < fieldCount; ++i) {
        Rect box = fieldBox(i);
        ui.text({place.x + left, box.position.y + 4}, labels[i], dim);
        drawFrame(ui, box, i == active ? barColor : backColor);
        std::string text = i == Password ? std::string(options.password.size(), '*') : textOf(i);
        while (Ui::textWidth(text) > box.size.x - 10) text.erase(0, 1); // show the end of a long one
        ui.text(box.position + glm::ivec2(4, 4), text, bright);
        if (i == active && glm::fract(time) < 0.5f) ui.box(box.position + glm::ivec2(4 + Ui::textWidth(text), 3), {1, 9}, bright);
    }

    std::string hint = "The password is only for hosting and joining.";
    for (int i = 0; i < buttonCount; ++i) {
        Rect box = button(i);
        drawFrame(ui, box, barColor);
        if (box.has(mouse)) {
            ui.box(box.position, box.size, markColor);
            hint = hints[i];
        }
        ui.text(box.position + glm::ivec2((box.size.x - Ui::textWidth(buttons[i])) / 2, 5), buttons[i], bright);
    }
    ui.text(place + glm::ivec2(left, 176), hint, dim);
    ui.text({(screen.x - Ui::textWidth(problem)) / 2, place.y - 16}, problem, red);
}
