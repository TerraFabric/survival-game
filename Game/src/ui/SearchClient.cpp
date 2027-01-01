#include "ui/SearchClient.h"

#include "controls/Controls.h"
#include "items/ItemClient.h"
#include "ui/ArtClient.h"
#include "ui/PaperWindowsClient.h"

#include <vox/ui/Ui.h>

#include <algorithm>
#include <cctype>
#include <utility>

static constexpr int height = 20;        // as a title
static constexpr int glassSize = 12;
static constexpr int textLeft = 16;      // behind the glass
static constexpr int clearWidth = 14;    // the cross at the right end
static constexpr std::size_t mostLetters = 24;

static std::string ToLower(std::string text)
{
    for (char& letter : text) letter = static_cast<char>(std::tolower(static_cast<unsigned char>(letter)));
    return text;
}

static std::string GetText(vox::Scene& scene, const std::string& name)
{
    const auto& texts = scene.Get<Searches>().texts;
    const auto found = texts.find(name);
    return found != texts.end() ? found->second : "";
}

// Only the end, if there is no room for all of it
static std::string FitText(vox::Scene& scene, std::string text, int width)
{
    while (!text.empty() && GetTextWidth(scene, Font::Hand, text) > width) text.erase(0, 1);
    return text;
}

// The line on which he writes, with a cross to end the search
static bool DrawField(vox::Scene& scene, const std::string& name, glm::ivec2 position, int width, std::string& text)
{
    auto& ui = scene.Get<vox::Ui>();
    auto& searches = scene.Get<Searches>();
    const bool typing = searches.typing == name;
    const int textWidth = width - textLeft - clearWidth;
    const glm::ivec2 textPosition = position + glm::ivec2(textLeft, 1);
    const std::string visible = FitText(scene, text, textWidth - 3);

    DrawPicture(scene, "icon_search", position + glm::ivec2(0, 4));
    if (text.empty()) WriteText(scene, Font::Hand, textPosition + glm::ivec2(3, 0), FitText(scene, "search", textWidth - 3), paleInk);
    WriteText(scene, Font::Hand, textPosition, visible, ink);
    if (typing) ui.Box(textPosition + glm::ivec2(GetTextWidth(scene, Font::Hand, visible) + 1, 4), {1, 13}, ink); // where the next letter comes
    ui.Box(position + glm::ivec2(textLeft - 2, 18), {textWidth + 2, 1}, typing ? softInk : paleInk);

    const glm::ivec2 clear = position + glm::ivec2(width - clearWidth, 0);
    const bool onClear = ui.IsMouseOver(clear, {clearWidth, height});
    DrawPicture(scene, "sign_no", clear + glm::ivec2(3, 7));
    if (onClear) DrawRing(scene, clear + glm::ivec2(1, 3), {12, 15});

    const bool pointed = ui.IsMouseOver(position, {width, height});
    if (pointed && WasClicked(scene))
    {
        searches.clicked = true;
        searches.typing = onClear ? "" : name;
        if (onClear) text.clear();
    }
    return pointed;
}

// Only the glass. A click on it starts the search
static bool DrawGlass(vox::Scene& scene, const std::string& name, glm::ivec2 position)
{
    const bool pointed = scene.Get<vox::Ui>().IsMouseOver(position - glm::ivec2(3, 0), {glassSize + 6, height});
    DrawPicture(scene, "icon_search", position + glm::ivec2(0, 4));
    if (!pointed) return false;
    DrawRing(scene, position + glm::ivec2(0, 2), {glassSize, 16});
    if (!WasClicked(scene)) return true;
    scene.Get<Searches>().clicked = true;
    scene.Get<Searches>().typing = name;
    return true;
}

SearchLook DrawSearch(vox::Scene& scene, const std::string& name, glm::ivec2 position, int titleWidth, int width)
{
    auto& searches = scene.Get<Searches>();
    std::string text = GetText(scene, name);
    SearchLook look;
    look.replacesTitle = searches.typing == name || !text.empty();
    look.pointed = look.replacesTitle ? DrawField(scene, name, position, width, text) : DrawGlass(scene, name, position + glm::ivec2(titleWidth + searchWidth - glassSize, 0));
    if (look.pointed) ClaimMouse(scene);
    searches.shown[name] = text;
    return look;
}

bool IsSearching(vox::Scene& scene, const std::string& name)
{
    return !GetText(scene, name).empty();
}

bool IsFound(vox::Scene& scene, const std::string& name, const std::string& rowText)
{
    return ToLower(rowText).find(ToLower(GetText(scene, name))) != std::string::npos;
}

static void Type(std::string& text, const std::string& typed)
{
    for (char letter : typed)
    {
        if (letter == '\b')
        {
            if (!text.empty()) text.pop_back();
        }
        else if (text.size() < mostLetters && !(text.empty() && letter == ' ')) // a space alone would look as if he searched for nothing
            text += letter;
    }
}

void UpdateSearches(vox::Scene& scene, float)
{
    auto& searches = scene.Get<Searches>();
    const auto& input = scene.Get<vox::Input>();
    searches.texts = std::exchange(searches.shown, {});
    if (WasPressed(scene, Action::Select) && !searches.clicked) searches.typing.clear(); // a click anywhere else. What he wrote stays
    searches.clicked = false;

    const auto field = searches.texts.find(searches.typing);
    if (field == searches.texts.end())
        searches.typing.clear(); // its paper was closed
    else
    {
        Type(field->second, input.GetTypedText());
        // These two are the same for every text, so they aren't Actions.
        if (input.WasPressed(vox::Key::Escape)) field->second.clear();
        if (input.WasPressed(vox::Key::Escape) || input.WasPressed(vox::Key::Enter)) searches.typing.clear();
    }
    scene.Get<Controls>().typing = !searches.typing.empty();
}

void AddSearches(vox::Scene& scene)
{
    scene.Add<Searches>();
}
