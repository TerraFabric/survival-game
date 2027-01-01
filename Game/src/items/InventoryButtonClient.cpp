#include "items/ItemClient.h"

#include "controls/Controls.h"
#include "ui/ArtClient.h"

#include <vox/ui/Ui.h>

#include <string>

static constexpr int margin = 12;    // to the edge of the window
static constexpr int buttonSize = 46;
static constexpr int iconSize = 24;
static constexpr int labelHeight = 16;
static constexpr int labelOverlap = 11; // this much of the label lies on the button

// A label with the key, on the lower edge of the button.
static void DrawKey(vox::Scene& scene, glm::ivec2 button)
{
    const std::string key = GetKeyName(scene, Action::OpenInventory);
    const int width = GetTextWidth(scene, Font::Hand, key) + 12;
    const glm::ivec2 position = button + glm::ivec2((buttonSize - width) / 2, buttonSize - labelOverlap);
    DrawPaper(scene, "label", position, {width, labelHeight});
    WriteText(scene, Font::Hand, position + glm::ivec2(6, -2), key, ink);
}

bool UpdateInventoryButton(vox::Scene& scene)
{
    const auto& ui = scene.Get<vox::Ui>();
    auto& inventory = scene.Get<Inventory>();
    const glm::ivec2 position(margin, ui.GetSize().y - margin - buttonSize - labelHeight + labelOverlap);
    const glm::ivec2 middle = position + buttonSize / 2;

    const bool pointed = glm::distance(glm::vec2(ui.GetMouse()), glm::vec2(middle)) < buttonSize / 2.0f; // it is round
    if (pointed && WasPressed(scene, Action::Select) && !scene.Get<ItemMenu>().item.IsValid()) inventory.open = !inventory.open;

    DrawPaper(scene, "button_round", position, {buttonSize, buttonSize});
    DrawPicture(scene, "icon_backpack", middle - iconSize / 2);
    if (pointed || inventory.open) DrawPicture(scene, "button_ring", position);
    DrawKey(scene, position);
    return pointed;
}
