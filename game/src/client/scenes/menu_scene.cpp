#include "menu_scene.h"
#include "world_scene.h"
#include "client/editor/editor_scene.h"
#include "server/world_files.h"
#include "shared/version.h"
#include <algorithm>
#include <engine/files.h>
#include <exception>
#include <engine/platform/input.h>
#include <engine/renderer/renderer.h>
#include <engine/scene/scene_manager.h>
#include <glm/gtc/constants.hpp>

// In UI pixels, from the corner of the book. The lines of its paper are 18 apart, and the text stands on them.
static const glm::ivec2 bookSize(481, 350);
static const int ringsX = 240, pageTop = 7, pageWidth = 232, pageHeight = 335; // the page turns around the rings
static const int leftX = 22, rightX = 260, contentWidth = 200, textX = 70, lineStep = 36;
static const int buttonsY = 94, fieldsY = 86, deleteY = 162, secondButtonsY = 220;
static const int worldsY = 68, shownWorlds = 12; // the list
static const float turnSeconds = 0.55f;

static const char* const labels[] = {"World", "Address", "Password"};
static const size_t longest[] = {longestWorldName, 60, 30}; // letters in each field
static const char* const buttons[] = {"Play alone", "Host a game", "Join a game", "Options", "Quit", "Map editor"};
static const char* const hints[] = {"Go on in one of your worlds, or start a new one.", "The same, and your friends can join you.", "Play in the game of a friend.",
                                    "Graphics and keys.", "", "Change the map that new worlds start with."};

MenuScene::MenuScene(const GameOptions& options, const std::string& problem) : options(options), problem(problem) {
    if (problem.empty()) return;
    const std::string played = options.world;
    turnTo(options.mode); // back where he was, because something there may have to be different
    turned = 1;
    if (options.mode != GameOptions::JoinGame) {
        const auto old = std::find(worlds.begin(), worlds.end(), played);
        chooseWorld(old == worlds.end() ? -1 : int(old - worlds.begin()));
        if (old == worlds.end()) this->options.world = played; // it didn't even begin
    }
    this->problem = problem; // last, because choosing a world clears it
}

std::vector<int> MenuScene::fields() const {
    if (options.mode == GameOptions::JoinGame) return {Address, Password};
    if (options.mode == GameOptions::Alone) return {World};
    return {World, Password};
}

// Right of the middle, to leave room for the map, but always completely on the screen.
glm::ivec2 MenuScene::book() const {
    glm::ivec2 room = screen - bookSize;
    return glm::max(glm::ivec2(std::min(room.x / 2 + 60, room.x - 8), room.y / 2), 0);
}
Rect MenuScene::fieldBox(int line) const { return {book() + glm::ivec2(rightX, fieldsY + line * lineStep), {contentWidth, 20}}; }
glm::ivec2 MenuScene::textStart(int line) const { return fieldBox(line).position + glm::ivec2(textX, 0); }
Rect MenuScene::button(int number) const { return {book() + glm::ivec2(rightX, buttonsY + number * lineStep), {contentWidth, lineStep}}; }
Rect MenuScene::secondButton(int number) const { return {book() + glm::ivec2(rightX, secondButtonsY + number * lineStep), {contentWidth, lineStep}}; }

std::string& MenuScene::textOf(int field) {
    if (field == World) return options.world;
    return field == Address ? options.address : options.password;
}

void MenuScene::press(int button) {
    if (button == PlayAlone) turnTo(GameOptions::Alone);
    if (button == HostIt) turnTo(GameOptions::HostGame);
    if (button == JoinIt) turnTo(GameOptions::JoinGame);
    if (button == ShowOptions) optionsScreen.toggle();
    if (button == Quit) scenes->quit();
    if (button == EditMap) {
        try {
            scenes->change(std::make_unique<EditorScene>(options));
        } catch (const std::exception& error) { // a mistake in the file of the map
            problem = error.what();
        }
    }
}

void MenuScene::chooseWorld(int number) {
    world = number;
    isAsking = false;
    options.world = world < 0 ? newWorldName(options.worlds) : worlds[world];
    problem.clear();
    if (world < 0) activate(World);
    else if (active == World && options.mode == GameOptions::HostGame) activate(Password);
}

void MenuScene::turnTo(GameOptions::Mode mode) {
    options.mode = mode;
    second = true;
    problem.clear();
    if (mode == GameOptions::JoinGame) return activate(Address);
    worlds = worldsIn(options.worlds);
    firstWorld = 0;
    active = World;
    chooseWorld(worlds.empty() ? -1 : 0); // the one he played last
}

void MenuScene::start(GameOptions::Mode mode) {
    if (mode == GameOptions::JoinGame && options.address.empty()) {
        problem = "Type the address of the host first.";
        activate(Address);
        return;
    }
    if (mode != GameOptions::JoinGame && world < 0) {
        if (std::string wrong = worldNameProblem(options.worlds, options.world); !wrong.empty()) {
            activate(World);
            problem = wrong;
            return;
        }
    }
    options.mode = mode;
    scenes->change(std::make_unique<WorldScene>(options));
}

std::string MenuScene::shownText(int field) { return field == Password ? std::string(options.password.size(), '*') : textOf(field); }

void MenuScene::activate(int field) {
    active = field;
    editor = {};
    editor.selectAll(textOf(field));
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

    const float step = seconds / turnSeconds;
    turned = second ? std::min(turned + step, 1.0f) : std::max(turned - step, 0.0f);
    if (second && canType(active)) { // also while the page still turns, for someone who types fast
        editor.type(input, textOf(active), {.longest = longest[active], .spaces = active != Address, .secret = active == Password});
        if (!input.typing().empty()) time = 0; // keep the cursor visible while typing
    }
    if (isTurning()) {
        mouse = glm::ivec2(-1); // nothing is where it seems to be
        return;
    }

    const bool click = input.wasPressed(Key::MouseLeft);
    if (!second) {
        for (int i = 0; click && i < buttonCount; ++i)
            if (button(i).has(mouse)) return press(i);
        return;
    }
    const std::vector<int> all = fields();
    for (int i = 0; i < int(all.size()); ++i) {
        if (!canType(all[i])) continue;
        const bool onField = fieldBox(i).has(mouse);
        if (click && onField && active != all[i]) {
            active = all[i];
            editor = {};
        }
        if (active == all[i]) editor.point(input, shownText(active), textStart(i), contentWidth - textX - 4, mouse, onField);
    }
    if (input.wasPressed(Key::Tab)) {
        size_t line = std::find(all.begin(), all.end(), active) - all.begin();
        do line = (line + 1) % all.size();
        while (!canType(all[line]) && all[line] != active);
        activate(all[line]);
    }
    if (options.mode != GameOptions::JoinGame) updateWorlds(input);
    if (click && canDelete()) updateDeleting();
    if (isAsking) { // the buttons wait for an answer
        if (input.wasPressed(Key::Escape)) isAsking = false;
        return;
    }
    if (input.wasPressed(Key::Escape) || (click && secondButton(1).has(mouse))) {
        second = false;
        problem.clear();
    } else if (input.wasPressed(Key::Enter) || (click && secondButton(0).has(mouse))) {
        start(options.mode);
    }
}

Rect MenuScene::worldLine(int line) const { return {book() + glm::ivec2(leftX, worldsY + line * 20), {contentWidth, 20}}; }

void MenuScene::updateWorlds(const Input& input) {
    firstWorld = glm::clamp(firstWorld - input.wheel(), 0, std::max(int(worlds.size()) - shownWorlds, 0));
    if (!input.wasPressed(Key::MouseLeft)) return;
    if (worldLine(0).has(mouse)) return chooseWorld(-1);
    for (int i = firstWorld; i < std::min(int(worlds.size()), firstWorld + shownWorlds); ++i)
        if (worldLine(1 + i - firstWorld).has(mouse)) return chooseWorld(i);
}

Rect MenuScene::deleteLine(int part) const {
    const glm::ivec2 place = book() + glm::ivec2(rightX, deleteY);
    if (part == 0) return {place, {contentWidth, 20}};
    return {place + glm::ivec2(part == 1 ? 0 : contentWidth / 2, 20), {contentWidth / 2, 20}};
}

void MenuScene::updateDeleting() {
    if (!isAsking) {
        isAsking = deleteLine(0).has(mouse);
        return;
    }
    if (deleteLine(2).has(mouse)) isAsking = false;
    if (!deleteLine(1).has(mouse)) return;
    try {
        deleteWorld(options.worlds, worlds[world]);
        turnTo(options.mode); // reads the list again
    } catch (const std::exception& error) {
        isAsking = false;
        problem = error.what();
    }
}

// --- Drawing

static void drawWithShadow(Ui& ui, const std::string& name, glm::ivec2 position, glm::ivec2 offset) {
    drawPicture(ui, name, position + offset, {0, 0, 0, 0.5f});
    drawPicture(ui, name, position);
}

static void drawBigButton(Ui& ui, Rect box, const std::string& label, glm::ivec2 mouse) {
    drawText(ui, Font::HandBig, box.position + glm::ivec2(12, 0), label, ink);
    if (box.has(mouse)) drawRing(ui, box.position + glm::ivec2(12, 0), textWidth(Font::HandBig, label), 38);
}

void MenuScene::drawFirstLeft(Ui& ui) const {
    drawPart(ui, "menu_book", {{ringsX - pageWidth, pageTop}, {pageWidth, pageHeight}}, book() + glm::ivec2(ringsX - pageWidth, pageTop));
    drawWithShadow(ui, "menu_photo", book() + glm::ivec2(18, 24), {3, 4});
    drawPicture(ui, "tape1", book() + glm::ivec2(98, 20));
}

void MenuScene::drawFirstRight(Ui& ui) const {
    drawPart(ui, "menu_book", {{ringsX, pageTop}, {pageWidth, pageHeight}}, book() + glm::ivec2(ringsX, pageTop));
    drawText(ui, Font::Title, book() + glm::ivec2(260, 4), "Survival", ink);
    drawText(ui, Font::Title, book() + glm::ivec2(302, 42), "game", ink);
    for (int i = 0; i < buttonCount; ++i) drawBigButton(ui, button(i), buttons[i], mouse);
}

void MenuScene::drawWorlds(Ui& ui) const {
    drawText(ui, Font::HandBig, book() + glm::ivec2(leftX, 22), "Your worlds", ink);
    auto draw = [&](int line, const std::string& name, bool chosen, glm::vec4 color) {
        const Rect box = worldLine(line);
        const std::string shown = fitText(name, contentWidth - 24, Font::Hand);
        if (box.has(mouse)) ui.box(box.position, box.size, shadeColor);
        drawText(ui, Font::Hand, box.position + glm::ivec2(10, 0), shown, color);
        if (chosen) drawRing(ui, box.position + glm::ivec2(10, 0), textWidth(Font::Hand, shown));
    };
    draw(0, "+ A new world", world < 0, greenInk);
    const int last = std::min(int(worlds.size()), firstWorld + shownWorlds);
    for (int i = firstWorld; i < last; ++i) draw(1 + i - firstWorld, worlds[i], world == i, ink);
    if (int(worlds.size()) > shownWorlds) drawScroll(ui, {worldLine(1).position, {contentWidth, shownWorlds * 20}}, firstWorld, shownWorlds, int(worlds.size()));
}

// The back of the page that turned: our worlds, or a few notes.
void MenuScene::drawSecondLeft(Ui& ui) const {
    drawPart(ui, "menu_book", {{ringsX - pageWidth, pageTop}, {pageWidth, pageHeight}}, book() + glm::ivec2(ringsX - pageWidth, pageTop));
    if (options.mode != GameOptions::JoinGame) return drawWorlds(ui);
    const std::vector<std::string> notes = {"A friend has to host a game first,", "and tell you the address.", "", "The password is only needed", "if your friend chose one."};
    for (int i = 0; i < int(notes.size()); ++i) drawText(ui, Font::Hand, book() + glm::ivec2(leftX, 68 + i * 18), notes[i], softInk);
}

void MenuScene::drawSecondRight(Ui& ui) {
    drawPart(ui, "menu_book", {{ringsX, pageTop}, {pageWidth, pageHeight}}, book() + glm::ivec2(ringsX, pageTop));
    const bool joins = options.mode == GameOptions::JoinGame;
    const std::string title = joins ? "Join a game" : options.mode == GameOptions::HostGame ? "Host a game" : "Play alone";
    const glm::ivec2 place = book() + glm::ivec2(rightX, 22);
    drawText(ui, Font::HandBig, place, title, ink);
    drawFilled(ui, "underline", {place + glm::ivec2(-3, 34), {textWidth(Font::HandBig, title) + 8, 3}});

    const std::vector<int> all = fields();
    for (int i = 0; i < int(all.size()); ++i) {
        const Rect box = fieldBox(i);
        drawText(ui, Font::Hand, box.position, labels[all[i]], softInk);
        if (!canType(all[i])) {
            drawText(ui, Font::Hand, textStart(i), fitText(options.world, contentWidth - textX - 4, Font::Hand), ink);
            continue;
        }
        const bool isActive = all[i] == active;
        (isActive ? editor : TextEditor()).draw(ui, shownText(all[i]), textStart(i), contentWidth - textX - 4, isActive && glm::fract(time) < 0.5f);
        if (isActive) drawFilled(ui, "underline", {textStart(i) + glm::ivec2(-3, 18), {contentWidth - textX, 3}});
    }
    auto drawDelete = [&](int part, const std::string& text, glm::vec4 color) {
        const Rect box = deleteLine(part);
        drawText(ui, Font::Hand, box.position, text, color);
        if (box.has(mouse) && (part > 0) == isAsking) drawRing(ui, box.position, textWidth(Font::Hand, text));
    };
    if (canDelete()) drawDelete(0, isAsking ? "Delete it for good?" : "Delete this world", isAsking ? redInk : softInk);
    if (canDelete() && isAsking) {
        drawDelete(1, "Yes, delete", redInk);
        drawDelete(2, "No, keep it", ink);
    }
    drawBigButton(ui, secondButton(0), joins ? "Join" : world < 0 ? "Start" : "Continue", mouse);
    drawBigButton(ui, secondButton(1), "Back", mouse);
    if (options.mode != GameOptions::HostGame) return;
    const char* const notes[] = {"Friends join with your address,", "UDP port 7777. Without a password,", "everyone who knows it can join."};
    for (int i = 0; i < 3; ++i) drawText(ui, Font::Small, book() + glm::ivec2(rightX, 298 + i * 12), notes[i], softInk);
}

void MenuScene::render(Renderer& renderer) {
    Ui& ui = renderer.ui;
    const glm::ivec2 place = book();
    drawFilled(ui, "menu_desk", {{0, 0}, screen});
    drawWithShadow(ui, "menu_map", place + glm::ivec2(-230, 200), {4, 6});
    drawWithShadow(ui, "menu_pencil", place + glm::ivec2(-110, 20), {4, 5});
    drawWithShadow(ui, "menu_book", place, {5, 7});

    // What lies flat: at the left the first pages until the turning one covers them, and at the right what it uncovers.
    if (turned < 1) drawFirstLeft(ui);
    else drawSecondLeft(ui);
    if (turned > 0) drawSecondRight(ui);
    else drawFirstRight(ui);

    // The page in between has the right side of the first pages on its front, and the left side of the second ones on its back.
    // We look straight down on it, so its width is the cosine of how far it has turned.
    if (turned > 0 && turned < 1) {
        const float angle = glm::smoothstep(0.0f, 1.0f, turned) * glm::pi<float>(), width = glm::cos(angle), dark = 0.3f * glm::sin(angle);
        const bool front = width > 0;
        const glm::ivec2 left = place + glm::ivec2(ringsX - pageWidth, pageTop), right = place + glm::ivec2(ringsX, pageTop);
        ui.box(front ? right : left, {pageWidth, pageHeight}, {0, 0, 0, 0.5f * dark}); // its shadow on the page below
        ui.fold(float(right.x), glm::abs(width));
        if (front) drawFirstRight(ui);
        else drawSecondLeft(ui);
        ui.box(front ? right : left, {pageWidth, pageHeight}, {0, 0, 0, dark}); // less light on it, the more it stands up
        ui.fold(0, 1);
    }
    drawPart(ui, "menu_book", {{ringsX - 8, 0}, {16, bookSize.y}}, place + glm::ivec2(ringsX - 8, 0)); // the rings hold it, so they are in front

    // On the desk, around the book
    for (int i = 0; i < buttonCount; ++i)
        if (!second && button(i).has(mouse))
            ui.text({place.x + (bookSize.x - Ui::textWidth(hints[i])) / 2, place.y + bookSize.y + 11}, hints[i], dim);
    if (!problem.empty()) {
        const int width = std::min(textWidth(Font::Hand, problem) + 24, screen.x - 8);
        const Rect note{{glm::clamp(place.x + (bookSize.x - width) / 2, 4, std::max(4, screen.x - width - 4)), std::max(place.y - 20, 2)}, {width, 26}};
        drawLabel(ui, note);
        drawText(ui, Font::Hand, note.position + glm::ivec2(12, 3), fitText(problem, width - 20, Font::Hand), redInk);
    }
    drawTextRight(ui, screen - glm::ivec2(6, 12), "version " + gameVersion(), dim);
    optionsScreen.render(ui, scenes->graphics);
}
