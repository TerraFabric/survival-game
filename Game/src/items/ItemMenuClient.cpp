#include "items/ItemClient.h"

#include "controls/Controls.h"
#include "items/ItemTypes.h"
#include "items/Equipment.h"
#include "ui/ArtClient.h"

#include <vox/ui/Ui.h>

#include <algorithm>
#include <functional>
#include <string>
#include <vector>

static constexpr int padding = 12; // left and right of the text
static constexpr int edge = 6;     // above and below the rows, where the paper is torn
static constexpr int rowHeight = 18;

static constexpr float menuTilt = 0.03f;
static constexpr float countMenuTilt = -0.02f;

// One row of the menu
struct MenuOption
{
    std::string text;
    int count;                      // of the pile. With more than one, a submenu asks how many
    std::function<void(int)> order; // what a click does, with how many
    const char* problem = nullptr;  // why it isn't possible now, then it is pale
};

// One row of the submenu
struct CountOption
{
    std::string text;
    int count;
};

static std::vector<CountOption> GetCountOptions(const std::string& verb, int count)
{
    std::vector<CountOption> options;
    options.push_back({verb + " all (" + std::to_string(count) + ")", count});
    const int half = count / 2;
    if (half > 1) options.push_back({verb + " 1/2 (" + std::to_string(half) + ")", half});
    options.push_back({verb + " 1", 1});
    return options;
}

// The server checks all of this again, but here the player sees it before he tries.
static std::vector<MenuOption> GetWorldOptions(vox::Scene& scene, vox::Entity ground, const Item& item)
{
    const auto& types = scene.Get<ItemTypes>();
    const auto& equipment = scene.Get<Equipment>();
    const ItemType& type = types.Get(item.type);

    std::vector<MenuOption> options;
    options.push_back({"Grab", item.count, [&scene, ground](int count) { OrderGrab(scene, ground, count); }});
    if (FindGrabTarget(types, equipment, item).place == GrabPlace::Nowhere && !NeedsStow(types, equipment, item))
        options.back().problem = type.isBulky ? "hands full" : "no room";
    if (type.wear) options.push_back({"Wear", 1, [&scene, ground](int) { OrderWear(scene, ground); }});
    return options;
}

// For something in furniture, or in a backpack on the ground
static std::vector<MenuOption> GetContainerOptions(vox::Scene& scene, const ItemPlace& place, const Item& item)
{
    const auto& types = scene.Get<ItemTypes>();
    const ItemType& type = types.Get(item.type);

    std::vector<MenuOption> options;
    options.push_back({"Grab", item.count, [&scene, place](int count) { OrderTake(scene, place, count); }});
    if (FindGrabTarget(types, scene.Get<Equipment>(), item).place == GrabPlace::Nowhere) options.back().problem = "no room";
    if (type.equippable) options.push_back({"Equip", 1, [&scene, place](int) { OrderEquip(scene, place); }});
    if (type.wear) options.push_back({"Wear", 1, [&scene, place](int) { OrderWear(scene, place); }});
    return options;
}

static std::vector<MenuOption> GetInventoryOptions(vox::Scene& scene, const ItemPlace& place, const Item& item)
{
    if (place.IsWorn()) return {{"Take off", 1, [&scene, place](int) { OrderDrop(scene, place, 1); }}};

    const auto& types = scene.Get<ItemTypes>();
    std::vector<MenuOption> options;
    if (types.Get(item.type).wear) options.push_back({"Wear", 1, [&scene, place](int) { OrderWear(scene, place); }});
    if (types.Get(item.type).equippable && place.worn) options.push_back({"Equip", 1, [&scene, place](int) { OrderEquip(scene, place); }});
    if (types.Get(item.type).equippable && !place.worn)
    {
        const auto slot = FindStowSlot(types, scene.Get<Equipment>());
        options.push_back({"Stow", 1, [&scene, place, slot](int) { OrderStow(scene, place, {*slot}); }});
        if (!slot) options.back().problem = "no room";
    }
    options.push_back({"Drop", item.count, [&scene, place](int count) { OrderDrop(scene, place, count); }});
    return options;
}

// The closest position where all of the note is in the window, also its tape and its shadow
static glm::ivec2 KeepInWindow(const vox::Ui& ui, glm::ivec2 position, glm::ivec2 size)
{
    return glm::max(glm::min(position, ui.GetSize() - size - 6), glm::ivec2(6));
}

// A yellow note that is held by tape. What comes after it is tilted like the note, until ResetTilt.
static void DrawNote(vox::Scene& scene, glm::ivec2 position, glm::ivec2 size, float tilt)
{
    scene.Get<vox::Ui>().SetTilt(position + size / 2, tilt);
    DrawPaper(scene, "note", position, size);
    DrawPicture(scene, "tape3", position + glm::ivec2(size.x / 2 - 11, -5));
}

static glm::ivec2 GetNoteSize(int width, int rows)
{
    return {width, rows * rowHeight + 2 * edge};
}

// Returns if the mouse is on it. enabled: or it is pale. open: it has a submenu that is shown now, so it keeps its ring
static bool DrawOption(vox::Scene& scene, glm::ivec2 position, int width, const std::string& text, bool enabled = true, bool open = false)
{
    const bool pointed = scene.Get<vox::Ui>().IsMouseOver(position, {width, rowHeight});
    const glm::ivec2 textPosition = position + glm::ivec2(padding, -1);
    WriteText(scene, Font::Hand, textPosition, text, enabled ? ink : paleInk);
    if (enabled && (pointed || open)) DrawRing(scene, textPosition, {GetTextWidth(scene, Font::Hand, text), 20});
    return pointed;
}

// The submenu, next to the menu. row: where the option is that it belongs to.
// Returns how many with the row under the mouse, or 0 if there is none
static int DrawCountMenu(vox::Scene& scene, glm::ivec2 row, int menuWidth, const std::string& verb, int count)
{
    auto& ui = scene.Get<vox::Ui>();
    const std::vector<CountOption> options = GetCountOptions(verb, count);
    int width = 0;
    for (const CountOption& option : options) width = std::max(width, GetTextWidth(scene, Font::Hand, option.text) + 2 * padding);
    const glm::ivec2 size = GetNoteSize(width, static_cast<int>(options.size()));

    // Without room on the right it goes to the left.
    glm::ivec2 position = row + glm::ivec2(menuWidth, -edge);
    if (position.x + size.x + 6 > ui.GetSize().x) position.x = row.x - size.x;
    position = KeepInWindow(ui, position, size);

    DrawNote(scene, position, size, countMenuTilt);
    int pointed = 0;
    for (int i = 0; i < static_cast<int>(options.size()); ++i)
        if (DrawOption(scene, position + glm::ivec2(0, edge + i * rowHeight), width, options[i].text)) pointed = options[i].count;
    ui.ResetTilt();
    return pointed;
}

static std::vector<MenuOption> GetOptions(vox::Scene& scene, const ItemRef& ref, const Item& item)
{
    if (!ref.place) return GetWorldOptions(scene, ref.ground, item);
    return ref.place->world != 0 ? GetContainerOptions(scene, *ref.place, item) : GetInventoryOptions(scene, *ref.place, item);
}

static std::string GetText(const MenuOption& option)
{
    if (option.problem) return option.text + " (" + option.problem + ")";
    return option.count > 1 ? option.text + " >" : option.text;
}

// What the menu is about. nullptr: it is closed, or the item isn't there anymore
static const Item* FindMenuItem(vox::Scene& scene, const ItemMenu& menu)
{
    if (menu.item.place && !scene.Get<Inventory>().open) return nullptr;
    return FindItem(scene, menu.item);
}

void UpdateItemMenu(vox::Scene& scene, float)
{
    auto& ui = scene.Get<vox::Ui>();
    auto& menu = scene.Get<ItemMenu>();

    if (WasPressed(scene, Action::OpenMenu))
    {
        const ItemRef& onPaper = scene.Get<Inventory>().pointedItem;
        menu = {onPaper.IsValid() ? onPaper : ItemRef{FindPointedItem(scene)}, ui.GetMouse()};
    }
    const Item* item = FindMenuItem(scene, menu);
    if (!item)
    {
        menu = {};
        return;
    }

    const std::string& name = scene.Get<ItemTypes>().Get(item->type).name;
    const std::string header = item->count > 1 ? name + " (" + std::to_string(item->count) + ")" : name;
    const std::vector<MenuOption> options = GetOptions(scene, menu.item, *item);

    int width = GetTextWidth(scene, Font::Marker, header) + 2 * padding;
    for (const MenuOption& option : options) width = std::max(width, GetTextWidth(scene, Font::Hand, GetText(option)) + 2 * padding);
    const glm::ivec2 size = GetNoteSize(width, static_cast<int>(options.size()) + 1);
    const glm::ivec2 position = KeepInWindow(ui, menu.position, size);
    const auto getRow = [&](int option) { return position + glm::ivec2(0, edge + (option + 1) * rowHeight); }; // below the name

    DrawNote(scene, position, size, menuTilt);
    WriteText(scene, Font::Marker, position + glm::ivec2(padding, edge - 1), header, ink);
    int pointed = -1;
    for (int i = 0; i < static_cast<int>(options.size()); ++i)
        if (DrawOption(scene, getRow(i), width, GetText(options[i]), !options[i].problem, menu.openOption == i)) pointed = i;
    ui.ResetTilt();

    // The submenu stays open when the mouse leaves its option, or he couldn't get to it.
    const auto hasSubmenu = [&](int option) { return options[option].count > 1 && !options[option].problem; };
    if (pointed >= 0) menu.openOption = pointed;
    if (menu.openOption >= static_cast<int>(options.size()) || (menu.openOption >= 0 && !hasSubmenu(menu.openOption))) menu.openOption = -1;

    int count = 0; // how many, if he clicks now
    int chosen = pointed;
    if (menu.openOption >= 0)
    {
        chosen = menu.openOption;
        count = DrawCountMenu(scene, getRow(chosen), width, options[chosen].text, options[chosen].count);
    }
    else if (pointed >= 0 && !options[pointed].problem)
        count = 1;

    if (!WasPressed(scene, Action::Select)) return;
    if (count == 0 && pointed >= 0) return; // it is pale, or it only opens the submenu
    if (count > 0) options[chosen].order(count);
    menu = {}; // a click anywhere else closes it
}
