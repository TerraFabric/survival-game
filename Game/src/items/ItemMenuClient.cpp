#include "items/ItemClient.h"

#include "building/BuildingClient.h"
#include "building/BuildingTypes.h"
#include "controls/Controls.h"
#include "crafting/CraftClient.h"
#include "crafting/RecipeBookClient.h"
#include "items/ItemTypes.h"
#include "items/Equipment.h"
#include "storage/Carry.h"
#include "storage/Storage.h"
#include "storage/StorageTypes.h"
#include "ui/ArtClient.h"
#include "skills/Skills.h"

#include <vox/ui/ScreenPosition.h>
#include <vox/ui/Ui.h>

#include <algorithm>
#include <functional>
#include <string>
#include <vector>

static constexpr int padding = 12; // left and right of the text
static constexpr int edge = 6;     // above and below the rows, where the paper is torn
static constexpr int rowHeight = 18;
static constexpr int mostTextWidth = 150; // a longer text rolls by while the mouse is on it

static constexpr float clickSeconds = 0.25f; // who holds the button longer on a wall looks around

static constexpr float menuTilt = 0.03f;
static constexpr float countMenuTilt = -0.02f;

// One row of the menu
struct MenuOption
{
    std::string text;
    int count;                      // of the pile. With more than one, a submenu asks how many
    std::function<void(int)> order; // what a click does, with how many
    std::string problem = {};       // why it isn't possible now, then it is pale. Empty if it is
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
    if (type.holds > 0) options.push_back({"Open", 1, [&scene, ground](int) { OrderOpen(scene, ground); }});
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
static bool DrawOption(vox::Scene& scene, glm::ivec2 position, int width, const std::string& text, bool enabled = true, bool open = false, float rollSeconds = 0)
{
    const bool pointed = scene.Get<vox::Ui>().IsMouseOver(position, {width, rowHeight});
    const glm::ivec2 textPosition = position + glm::ivec2(padding, -1);
    const int room = width - 2 * padding;
    WriteTextInRoom(scene, Font::Hand, textPosition, room, text, enabled ? ink : paleInk, rollSeconds);
    if (enabled && (pointed || open)) DrawRing(scene, textPosition, {std::min(GetTextWidth(scene, Font::Hand, text), room), 20});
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

// What he can make there. belongs: is this recipe for the menu?
static void AddCraftOptions(vox::Scene& scene, std::vector<MenuOption>& options, const CraftTarget& target, const std::function<bool(const Recipe&)>& belongs)
{
    const std::vector<Recipe>& recipes = scene.Get<Recipes>().GetAll();
    for (std::size_t i = 0; i < recipes.size(); ++i)
    {
        if (!belongs(recipes[i])) continue;
        const auto number = static_cast<std::uint16_t>(i);
        options.push_back({recipes[i].order, 1, [&scene, number, target](int) { OrderCraft(scene, number, target); }, FindCraftProblem(scene, recipes[i], target)});
    }
}

static std::vector<MenuOption> GetStorageOptions(vox::Scene& scene, vox::Entity storage)
{
    std::vector<MenuOption> options;
    if (GetStorageType(scene, storage).drink) options.push_back({"Drink", 1, [&scene, storage](int) { OrderDrink(scene, storage); }});
    if (GetStorageType(scene, storage).holds > 0) options.push_back({"Open", 1, [&scene, storage](int) { OrderOpen(scene, storage); }});
    if (GetStorageType(scene, storage).weight > 0)
    {
        const auto& equipment = scene.Get<Equipment>();
        const std::string problem = equipment.furnitureWeight > 0 ? "hands full" : "";
        const bool isTooHeavy = !CanCarryFurniture(equipment, GetFurnitureWeight(scene, storage)); // from far away we don't know what is inside, and the server says it
        options.push_back({"Pick up", 1, [&scene, storage](int) { OrderPickUp(scene, storage); }, problem.empty() && isTooHeavy ? "too heavy" : problem});
        options.push_back({"Push", 1, [&scene, storage](int) { OrderPush(scene, storage); }, problem});
    }
    const std::string& station = GetStorageType(scene, storage).station;
    if (station.empty()) return options;
    options.push_back({"Recipes", 1, [&scene, storage](int) { OpenRecipeBook(scene, storage); }});
    AddCraftOptions(scene, options, {.station = storage}, [&](const Recipe& recipe) { return recipe.station == station; });
    return options;
}

static std::vector<MenuOption> GetBlueprintOptions(vox::Scene& scene, vox::Entity blueprint)
{
    std::vector<MenuOption> options;
    const std::string missing = FindMissingToBuild(GetReach(scene), scene.Get<Skills>(), blueprint);
    options.push_back({"Build", 1, [&scene, blueprint](int) { OrderBuild(scene, blueprint); }, missing.empty() ? "" : "needs " + missing});
    options.push_back({"Cancel", 1, [&scene, blueprint](int) { OrderCancel(scene, blueprint); }});
    if (!CanReachToBuild(FindOwnPlayer(scene), GetBuildPlace(blueprint).position)) options.back().problem = "too far away";
    return options;
}

static std::vector<MenuOption> GetBuildingOptions(vox::Scene& scene, vox::Entity building)
{
    const std::string missing = FindMissingToTakeApart(GetReach(scene), scene.Get<BuildingTypes>().GetAll().at(GetTypeToTakeApart(building)));
    return {{"Take apart", 1, [&scene, building](int) { OrderTakeApart(scene, building); }, missing.empty() ? "" : "needs " + missing}};
}

static std::vector<MenuOption> GetOptions(vox::Scene& scene, const ItemRef& ref, const Item& item)
{
    if (ref.place && ref.place->IsWorn()) return GetInventoryOptions(scene, *ref.place, item);
    std::vector<MenuOption> options;
    if (!ref.place)
        options = GetWorldOptions(scene, ref.ground, item);
    else
        options = ref.place->world != 0 ? GetContainerOptions(scene, *ref.place, item) : GetInventoryOptions(scene, *ref.place, item);
    if (const auto& meal = scene.Get<ItemTypes>().Get(item.type).meal) // the first, he looks for it when he is hungry
        options.insert(options.begin(), {meal->isDrink ? "Drink" : "Eat", 1, [&scene, ref](int) { OrderEat(scene, ref); }});
    AddCraftOptions(scene, options, {.material = ref}, [&](const Recipe& recipe) { return IsMaterial(recipe, item); });
    return options;
}

static std::string GetText(const MenuOption& option)
{
    if (!option.problem.empty()) return option.text + " (" + option.problem + ")";
    return option.count > 1 ? option.text + " >" : option.text;
}

// What is on the note
struct MenuContent
{
    std::string header;
    std::vector<MenuOption> options; // none: it is closed, or what it was about isn't there anymore
};

static MenuContent GetContent(vox::Scene& scene, const ItemMenu& menu)
{
    if (const vox::Entity storage = menu.storage; storage.IsValid())
        return {GetStorageType(scene, storage).name, GetStorageOptions(scene, storage)};
    if (const vox::Entity blueprint = menu.blueprint; blueprint.IsValid())
        return {scene.Get<BuildingTypes>().GetAll().at(blueprint.Get<Blueprint>().type).name, GetBlueprintOptions(scene, blueprint)};

    if (const vox::Entity building = menu.building; building.IsValid())
        return {scene.Get<BuildingTypes>().GetAll().at(GetTypeToTakeApart(building)).name, GetBuildingOptions(scene, building)};

    if (menu.item.place && !scene.Get<Inventory>().open) return {};
    const Item* item = FindItem(scene, menu.item);
    if (!item) return {};
    const std::string& name = scene.Get<ItemTypes>().Get(item->type).name;
    return {item->count > 1 ? name + " (" + std::to_string(item->count) + ")" : name, GetOptions(scene, menu.item, *item)};
}

// For a tab: the same menu as in the world, at the place of the thing, so he sees which one it is about.
static ItemMenu OpenTabMenu(vox::Scene& scene, vox::Entity container)
{
    const glm::ivec2 position = vox::GetScreenPosition(scene, container.GetWorldPosition()).value_or(scene.Get<vox::Ui>().GetMouse());
    if (container.Has<Storage>()) return {.storage = container, .position = position};
    return {.item = {container}, .position = position};
}

static ItemMenu OpenMenu(vox::Scene& scene)
{
    if (const vox::Entity container = scene.Get<Inventory>().pointedTab; container.IsValid()) return OpenTabMenu(scene, container);
    const ItemRef& onPaper = scene.Get<Inventory>().pointedItem;
    return {onPaper.IsValid() ? onPaper : ItemRef{FindPointedItem(scene)}, FindPointedStorage(scene), FindPointedBlueprint(scene), {}, scene.Get<vox::Ui>().GetMouse()};
}

// For a wall, see BuildingPress.
static void OpenBuildingMenu(vox::Scene& scene, ItemMenu& menu, float seconds)
{
    auto& press = scene.Get<BuildingPress>();
    press.seconds += seconds;
    if (WasPressed(scene, Action::OpenMenu)) press = {menu.IsOpen() ? vox::Entity() : FindPointedBuilding(scene)};
    if (!WasReleased(scene, Action::OpenMenu)) return;
    if (press.building.IsValid() && press.seconds < clickSeconds) menu = {.building = press.building, .position = scene.Get<vox::Ui>().GetMouse()};
    press = {};
}

void UpdateItemMenu(vox::Scene& scene, float seconds)
{
    auto& ui = scene.Get<vox::Ui>();
    auto& menu = scene.Get<ItemMenu>();

    if (WasPressed(scene, Action::OpenMenu)) menu = OpenMenu(scene);
    OpenBuildingMenu(scene, menu, seconds);
    const MenuContent content = GetContent(scene, menu);
    const std::string& header = content.header;
    const std::vector<MenuOption>& options = content.options;
    if (options.empty())
    {
        menu = {};
        return;
    }

    int width = GetTextWidth(scene, Font::Marker, header);
    for (const MenuOption& option : options) width = std::max(width, GetTextWidth(scene, Font::Hand, GetText(option)));
    width = std::min(width, mostTextWidth) + 2 * padding;
    const glm::ivec2 size = GetNoteSize(width, static_cast<int>(options.size()) + 1);
    const glm::ivec2 position = KeepInWindow(ui, menu.position, size);
    const auto getRow = [&](int option) { return position + glm::ivec2(0, edge + (option + 1) * rowHeight); }; // below the name

    DrawNote(scene, position, size, menuTilt);
    menu.seconds += seconds;
    WriteTextInRoom(scene, Font::Marker, position + glm::ivec2(padding, edge - 1), width - 2 * padding, header, ink, menu.seconds);
    int pointed = -1;
    for (int i = 0; i < static_cast<int>(options.size()); ++i)
        if (DrawOption(scene, getRow(i), width, GetText(options[i]), options[i].problem.empty(), menu.openOption == i, menu.pointedOption == i ? menu.pointedSeconds : 0)) pointed = i;
    ui.ResetTilt();

    menu.pointedSeconds = pointed == menu.pointedOption ? menu.pointedSeconds + seconds : 0;
    menu.pointedOption = pointed;

    // The submenu stays open when the mouse leaves its option, or he couldn't get to it.
    const auto hasSubmenu = [&](int option) { return options[option].count > 1 && options[option].problem.empty(); };
    if (pointed >= 0) menu.openOption = pointed;
    if (menu.openOption >= static_cast<int>(options.size()) || (menu.openOption >= 0 && !hasSubmenu(menu.openOption))) menu.openOption = -1;

    int count = 0; // how many, if he clicks now
    int chosen = pointed;
    if (menu.openOption >= 0)
    {
        chosen = menu.openOption;
        count = DrawCountMenu(scene, getRow(chosen), width, options[chosen].text, options[chosen].count);
    }
    else if (pointed >= 0 && options[pointed].problem.empty())
        count = 1;

    if (!WasPressed(scene, Action::Select)) return;
    if (count == 0 && pointed >= 0) return; // it is pale, or it only opens the submenu
    if (count > 0) options[chosen].order(count);
    menu = {}; // a click anywhere else closes it
}
