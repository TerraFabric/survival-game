#include "ui/WidgetsClient.h"

#include "controls/Controls.h"
#include "ui/ArtClient.h"
#include "ui/PaperWindowsClient.h"

#include <vox/ui/Ui.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <utility>

static constexpr glm::ivec2 tabSize(34, 25); // in pixels of the ui
static constexpr int firstTab = 8;           // below the upper edge of the paper
static constexpr int tabHidden = 7;          // this much of a tab is under the paper
static constexpr int chosenLonger = 6;

static constexpr int margin = 12;      // to the edge of the window
static constexpr int buttonSize = 46;
static constexpr int buttonStep = 54;  // from one to the next
static constexpr int iconSize = 24;
static constexpr int labelHeight = 16;
static constexpr int labelOverlap = 11; // this much of the label lies on the button

static std::string ToCapitals(std::string text)
{
    for (char& letter : text) letter = static_cast<char>(std::toupper(static_cast<unsigned char>(letter)));
    return text;
}

int GetTitleWidth(vox::Scene& scene, std::string title)
{
    return GetTextWidth(scene, Font::Marker, ToCapitals(std::move(title)));
}

void DrawTitle(vox::Scene& scene, glm::ivec2 position, std::string title, bool ringed)
{
    title = ToCapitals(std::move(title));
    WriteText(scene, Font::Marker, position, title, ink);
    const int width = GetTextWidth(scene, Font::Marker, title);
    DrawUnderline(scene, position + glm::ivec2(-3, 18), width + 6);
    if (ringed) DrawRing(scene, position, {width, 20});
}

glm::ivec2 GetTabPosition(glm::ivec2 corner, int tab)
{
    return corner + glm::ivec2(-tabHidden, firstTab + tab * tabStep);
}

bool IsTabPointed(vox::Scene& scene, glm::ivec2 position)
{
    return scene.Get<vox::Ui>().IsMouseOver(position + glm::ivec2(tabHidden, 0), tabSize - glm::ivec2(tabHidden, 0));
}

void DrawTab(vox::Scene& scene, glm::ivec2 position, const std::string& icon, bool chosen, bool ringed)
{
    const int longer = chosen ? chosenLonger : 0;
    const glm::ivec2 iconPosition = position + glm::ivec2(tabHidden + 4 + longer, 4);
    DrawPaper(scene, chosen ? "tab_chosen" : "tab", position, tabSize + glm::ivec2(longer, 0));
    DrawPicture(scene, icon, iconPosition);
    if (ringed) DrawRing(scene, iconPosition, {16, 16});
}

glm::ivec2 GetTopTabPosition(glm::ivec2 corner, int tab)
{
    return corner + glm::ivec2(tab * (topTabSize.x + 4), -topTabSize.y);
}

bool UpdateTopTab(vox::Scene& scene, glm::ivec2 position, const std::string& text, bool chosen)
{
    const bool pointed = scene.Get<vox::Ui>().IsMouseOver(position, topTabSize);
    const glm::ivec2 textPosition = position + glm::ivec2((topTabSize.x - GetTextWidth(scene, Font::Hand, text)) / 2, 0);
    if (pointed) ClaimMouse(scene);
    DrawPaper(scene, chosen ? "tab_chosen" : "tab", position, topTabSize + glm::ivec2(0, tabHidden));
    WriteText(scene, Font::Hand, textPosition, text, chosen ? ink : softInk);
    if (pointed) DrawRing(scene, textPosition, {GetTextWidth(scene, Font::Hand, text), 20});
    return pointed;
}

// A label with the key, on the lower edge of a button. size: of the button
static void DrawKey(vox::Scene& scene, glm::ivec2 button, glm::ivec2 size, Action action)
{
    const std::string key = GetKeyName(scene, action);
    const int width = GetTextWidth(scene, Font::Hand, key) + 12;
    const glm::ivec2 position = button + glm::ivec2((size.x - width) / 2, size.y - labelOverlap);
    DrawPaper(scene, "label", position, {width, labelHeight});
    WriteText(scene, Font::Hand, position + glm::ivec2(6, -2), key, ink);
}

bool DrawRoundButton(vox::Scene& scene, int place, const std::string& icon, Action action, bool open)
{
    const auto& ui = scene.Get<vox::Ui>();
    const glm::ivec2 position(margin + place * buttonStep, ui.GetSize().y - margin - buttonSize - labelHeight + labelOverlap);
    const glm::ivec2 middle = position + buttonSize / 2;
    const bool isNear = glm::distance(glm::vec2(ui.GetMouse()), glm::vec2(middle)) < buttonSize / 2.0f; // it is round
    const bool pointed = isNear && !scene.Get<PaperWindows>().pointed; // or a paper lies on it

    DrawPaper(scene, "button_round", position, {buttonSize, buttonSize});
    DrawPicture(scene, icon, middle - iconSize / 2);
    if (pointed || open) DrawPicture(scene, "button_ring", position);
    DrawKey(scene, position, glm::ivec2(buttonSize), action);
    return pointed;
}

void DrawKeySign(vox::Scene& scene, glm::ivec2 position, const std::string& icon, Action action, bool bright)
{
    DrawPicture(scene, "sign", position + glm::ivec2(2, 3), 1, {0, 0, 0, 0.35f}); // its shadow
    DrawPicture(scene, "sign", position, 1, bright ? glm::vec4(1, 0.84f, 0.38f, 1) : glm::vec4(1));
    DrawPicture(scene, icon, position + (34 - GetPictureSize(scene, icon)) / 2, 1, {1, 1, 1, bright ? 1.0f : 0.55f});
    DrawKey(scene, position, glm::ivec2(34, 44), action); // a bit more than the picture, or it would cover the icon
}

int Scroll(vox::Scene& scene, float& scrolled, bool pointed, int hidden)
{
    if (pointed) scrolled -= scene.Get<vox::Input>().GetWheel();
    scrolled = std::clamp(scrolled, 0.0f, static_cast<float>(hidden)); // also if there are fewer rows now
    return static_cast<int>(std::round(scrolled));
}

void DrawScrollBar(vox::Scene& scene, glm::ivec2 position, int height, int first, int shown, int count)
{
    auto& ui = scene.Get<vox::Ui>();
    ui.Box(position, {2, height}, {glm::vec3(ink), 0.15f});
    ui.Box(position + glm::ivec2(0, height * first / count), {2, height * shown / count}, softInk);
}
