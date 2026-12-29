#include "options_screen.h"
#include "client/ui/work_details.h"
#include <algorithm>
#include <engine/platform/input.h>

// Sizes in UI pixels
static const int rowHeight = 18, tabHeight = 24, rowsStart = Panel::titleHeight + tabHeight;
static const int windowWidth = 280, resetY = rowsStart + actionCount * rowHeight + 6, leaveY = resetY + 26;

static const char* const pageNames[] = {"Graphics", "Keys"};
static const char* const actionLabels[actionCount] = // in the order of Action
    {"Walk up", "Walk left", "Walk down", "Walk right", "Run", "Jump, also through a window", "Inventory", "Skills", "Crafting", "Building", "Health", "Map", "Open or close a door", "Turn what you place", "Hold to move the camera"};
static const int frameLimits[] = {0, 30, 60, 120, 144, 240}; // 0 is none

Rect OptionsScreen::tab(int number) const { return {panel.position + glm::ivec2(Panel::side + 6 + number * 90, Panel::titleHeight), {80, 20}}; }
Rect OptionsScreen::row(int line) const {
    return {panel.position + glm::ivec2(Panel::side, rowsStart + line * rowHeight), {windowWidth - 2 * Panel::side, rowHeight}};
}
Rect OptionsScreen::resetButton() const { return {panel.position + glm::ivec2(windowWidth - Panel::side - 60, resetY), {60, 18}}; }
Rect OptionsScreen::leaveButton() const { return {panel.position + glm::ivec2(windowWidth - Panel::side - 110, leaveY), {110, 18}}; }
Rect OptionsScreen::sureButton() const { return {panel.position + glm::ivec2(windowWidth - Panel::side - 102, leaveY), {48, 18}}; }
Rect OptionsScreen::stayButton() const { return {panel.position + glm::ivec2(windowWidth - Panel::side - 48, leaveY), {48, 18}}; }
glm::ivec2 OptionsScreen::windowSize() const { return {windowWidth, (leaveWarning.empty() ? resetY : leaveY) + 20 + Panel::bottom}; }

void OptionsScreen::toggle() {
    panel.open = !panel.open;
    waiting.reset();
    asking = false;
}

std::vector<OptionsScreen::Line> OptionsScreen::lines(const Graphics& graphics) const {
    std::vector<Line> lines;
    if (page == KeysPage) {
        for (int i = 0; i < actionCount; ++i)
            lines.push_back({actionLabels[i], waiting == Action(i) ? "press a key.." : keyName(settings().keys[i])});
        return lines;
    }
    auto onOff = [](bool on) { return std::string(on ? "On" : "Off"); };
    const char* const sizes[] = {"Small", "Normal", "Large"};
    lines.push_back({"Fullscreen", onOff(graphics.fullscreen), true, {"F11 does the same"}});
    lines.push_back({"Vsync", onOff(graphics.vsync), true, {"Shows as many frames as your monitor can,", "and never parts of two at once"}});
    lines.push_back({"Most frames each second", graphics.mostFrames > 0 ? std::to_string(graphics.mostFrames) : "No limit", !graphics.vsync,
                     {graphics.vsync ? "Only without vsync" : "A limit keeps the computer cooler"}});
    lines.push_back({"Interface size", sizes[graphics.interfaceSize + 1], true, {"As far as it fits in the window"}});
    lines.push_back({"Shadows", onOff(graphics.shadows), true, {"Off is faster"}});
    lines.push_back({"Edge lines", onOff(graphics.edgeLines), true, {"The thin lines on models"}});
    lines.push_back({"Show the frame rate", onOff(settings().showFrameRate), true, {"While playing, in the top right corner"}});
    return lines;
}

// The next choice of this line. The order has to be the same as in lines().
void OptionsScreen::change(int line, Graphics& graphics) {
    if (page == KeysPage) {
        waiting = Action(line);
        return;
    }
    if (line == 0) graphics.fullscreen = !graphics.fullscreen;
    if (line == 1) graphics.vsync = !graphics.vsync;
    if (line == 2) {
        const int* next = std::upper_bound(std::begin(frameLimits), std::end(frameLimits), graphics.mostFrames);
        graphics.mostFrames = next == std::end(frameLimits) ? 0 : *next;
    }
    if (line == 3) graphics.interfaceSize = graphics.interfaceSize == 1 ? -1 : graphics.interfaceSize + 1;
    if (line == 4) graphics.shadows = !graphics.shadows;
    if (line == 5) graphics.edgeLines = !graphics.edgeLines;
    if (line == 6) settings().showFrameRate = !settings().showFrameRate;
}

void OptionsScreen::update(const Input& input, Graphics& graphics) {
    panel.update(input, windowSize(), false);
    if (!panel.open) {
        waiting.reset();
        asking = false;
        return;
    }

    if (waiting) {
        const Key key = input.pressedKey();
        if (key == Key::None) return;
        // These always do the same: the mouse is for clicking, and Escape stops and closes things.
        const bool fixed = key == Key::MouseLeft || key == Key::MouseRight || key == Key::Escape;
        if (!fixed) {
            setKey(*waiting, key);
            saveSettings();
        }
        waiting.reset();
        return;
    }
    if (!panel.hasMouse() || !input.wasPressed(Key::MouseLeft)) return;

    if (asking) {
        leaving = panel.isOver(sureButton());
        if (leaving || panel.isOver(stayButton())) {
            asking = false;
            return;
        }
    } else if (!leaveWarning.empty() && panel.isOver(leaveButton())) {
        asking = true;
        return;
    }

    for (int i = 0; i < pageCount; ++i)
        if (panel.isOver(tab(i))) page = Page(i);
    const std::vector<Line> all = lines(graphics);
    for (int i = 0; i < int(all.size()); ++i)
        if (all[i].possible && panel.isOver(row(i))) change(i, graphics);
    if (panel.isOver(resetButton())) {
        const Settings usual;
        if (page == KeysPage) std::copy(std::begin(usual.keys), std::end(usual.keys), std::begin(settings().keys));
        else graphics = usual.graphics, settings().showFrameRate = usual.showFrameRate;
    }
    if (waiting) return; // nothing is different yet
    settings().graphics = graphics;
    saveSettings();
}

void OptionsScreen::render(Ui& ui, const Graphics& graphics) const {
    if (!panel.open) return;
    panel.draw(ui, "Options");
    for (int i = 0; i < pageCount; ++i) {
        const glm::ivec2 text = tab(i).position + glm::ivec2(10, 0);
        drawText(ui, Font::Hand, text, pageNames[i], i == page || panel.isOver(tab(i)) ? ink : softInk);
        if (i == page) drawRing(ui, text, textWidth(Font::Hand, pageNames[i]));
    }

    const std::vector<Line> all = lines(graphics);
    const Line* pointed = nullptr;
    for (int i = 0; i < int(all.size()); ++i) {
        const Rect place = row(i);
        const bool isWaiting = page == KeysPage && waiting == Action(i);
        if (panel.isOver(place)) {
            pointed = &all[i];
            if (all[i].possible) ui.box(place.position, place.size, shadeColor);
        }
        ui.box(place.position + glm::ivec2(0, rowHeight - 1), {place.size.x, 1}, ruleColor);
        drawText(ui, Font::Hand, place.position + glm::ivec2(6, -1), all[i].label, all[i].possible ? ink : softInk);
        drawTextRight(ui, place.position + glm::ivec2(place.size.x - 8, -1), all[i].value, isWaiting ? redInk : all[i].possible ? ink : softInk, Font::Hand);
    }
    const std::string hint = page == KeysPage ? "Click one, then press its new key" : "Click one to change it";
    ui.text({panel.position.x + Panel::side + 6, resetButton().position.y + 6}, hint, softInk);
    drawButton(ui, panel, resetButton(), "Reset", true);
    if (asking) {
        for (int i = 0; i < int(leaveWarning.size()); ++i)
            ui.text(panel.position + glm::ivec2(Panel::side, leaveY + 1 + i * 10), leaveWarning[i], redInk);
        drawButton(ui, panel, sureButton(), "Leave", true);
        drawButton(ui, panel, stayButton(), "Stay", true);
    } else if (!leaveWarning.empty()) {
        drawButton(ui, panel, leaveButton(), "Leave the game", true);
    }
    if (pointed && !pointed->tip.empty()) drawTooltip(ui, panel.mouse, panel.screen, pointed->tip);
}
