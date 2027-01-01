#include "items/ItemClient.h"

#include "controls/Controls.h"
#include "items/Containers.h"
#include "items/Equipment.h"
#include "items/ItemTypes.h"
#include "storage/Carry.h"
#include "storage/Storage.h"
#include "storage/StorageTypes.h"
#include "ui/ArtClient.h"
#include "ui/PaperWindowsClient.h"
#include "ui/SearchClient.h"
#include "ui/WidgetsClient.h"

#include <vox/network/Client.h>
#include <vox/ui/Ui.h>

#include <algorithm>
#include <iomanip>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

static constexpr int margin = 12;    // to the edge of the window
static constexpr int gap = 14;       // between two papers
static constexpr int firstRow = 27;  // below the title
static constexpr int rowHeight = paperRowHeight;
static constexpr int belowRows = 15;
static constexpr int iconWidth = 21; // with the space after it

// Each place where things are is a paper of its own, and we know it by its look.
struct PaperStyle
{
    const char* paper;
    const char* tape;
    float tilt;
    int width;    // room for the title, the search and the weight, or the tabs would jump when he chooses another container
    int left;     // where the text starts
    int mostRows; // it scrolls if there are more, until he makes it larger. All papers together fit into the smallest window
};

static constexpr PaperStyle handsStyle{"paper_card", "tape4", -0.05f, 144, 12, 1};
static constexpr PaperStyle backStyle{"paper_lined", "tape1", -0.02f, 208, 25, 8};
static constexpr PaperStyle groundStyle{"paper_ground", "tape2", 0.025f, 212, 16, 12};
static constexpr PaperStyle clothesStyle{"paper_crumpled", "tape5", 0.045f, 154, 12, 3};

std::string GetIconName(const ItemType& type)
{
    return "item_" + type.id;
}

// Three digits are enough: 0.25, 3.2 or 14.5
static std::string GetWeightText(float weight)
{
    std::ostringstream text;
    text << std::setprecision(3) << weight;
    return text.str();
}

static std::string GetWeightText(const ItemTypes& types, const Container& container)
{
    return GetWeightText(GetWeight(types, container)) + " / " + GetWeightText(container.maxWeight) + " kg";
}

// One line of a paper
struct ItemRow
{
    ItemRef ref;
    const Item* item;
};

static void DrawItem(vox::Scene& scene, glm::ivec2 position, const Item& item, bool ringed)
{
    const ItemType& type = scene.Get<ItemTypes>().Get(item.type);
    const glm::ivec2 namePosition = position + glm::ivec2(iconWidth, 0);
    int width = GetTextWidth(scene, Font::Hand, type.name);

    DrawPicture(scene, GetIconName(type), position + glm::ivec2(0, 2));
    WriteText(scene, Font::Hand, namePosition, type.name, ink);
    if (item.count > 1)
    {
        const std::string count = " x" + std::to_string(item.count);
        WriteText(scene, Font::Hand, namePosition + glm::ivec2(width, 0), count, softInk);
        width += GetTextWidth(scene, Font::Hand, count);
    }
    if (ringed) DrawRing(scene, namePosition, {width, rowHeight});
}

// Is this what the mouse is on, what it drags, or what the menu is about? Then it gets a ring.
static bool IsRinged(vox::Scene& scene, const ItemRef& item, glm::ivec2 position, glm::ivec2 size)
{
    const bool pointed = scene.Get<vox::Ui>().IsMouseOver(position, size);
    auto& inventory = scene.Get<Inventory>();
    if (pointed)
    {
        inventory.pointedItem = item;
        ClaimMouse(scene);
    }
    if (const ItemRef& inMenu = scene.Get<ItemMenu>().item; inMenu.IsValid()) return inMenu == item;
    return inventory.IsDragging() ? inventory.drag->item == item : pointed;
}

// Each container has its own search, also if the same sheet shows them.
static std::string GetSearchName(const Paper& paper)
{
    if (paper.kind == Paper::Kind::Ground) return "ground";
    if (paper.container.world != 0) return "container " + std::to_string(paper.container.world);
    return "worn " + std::to_string(int(paper.container.worn));
}

// What a paper says above its items
struct PaperTitle
{
    std::string text;
    std::string weight;
    ItemRef item; // what the title itself is about: something that he wears. None for the others
    const char* withoutItems = "empty";
};

// The title, or the search instead of it. Hands have none, there is only one thing in them
static void UpdateTitle(vox::Scene& scene, const Paper& paper, const PaperStyle& style, glm::ivec2 position, glm::ivec2 size, const PaperTitle& title)
{
    const auto& inventory = scene.Get<Inventory>();
    const glm::ivec2 titlePosition = position + glm::ivec2(style.left, 4);
    const int weightLeft = size.x - 15 - GetTextWidth(scene, Font::Hand, title.weight);
    WriteText(scene, Font::Hand, position + glm::ivec2(weightLeft, 6), title.weight, softInk);

    SearchLook search;
    if (paper.kind != Paper::Kind::Hands)
        search = DrawSearch(scene, GetSearchName(paper), titlePosition, GetTitleWidth(scene, title.text), weightLeft - style.left - 8);
    if (search.replacesTitle) return;

    bool ringed = !search.pointed && title.item.IsValid() && IsRinged(scene, title.item, position, {size.x, firstRow});
    const bool isNewPlace = inventory.IsDragging() && !IsOn(inventory.drag->item, paper);
    if (isNewPlace && inventory.pointedPaper == paper && !FindProblem(scene, inventory.drag->item, paper)) ringed = true; // it would go here
    DrawTitle(scene, titlePosition, title.text, ringed);
}

// Without those that he doesn't search for
static std::vector<ItemRow> FindRows(vox::Scene& scene, const Paper& paper, std::vector<ItemRow> rows)
{
    if (paper.kind == Paper::Kind::Hands) return rows;
    std::erase_if(rows, [&](const ItemRow& row) { return !IsFound(scene, GetSearchName(paper), scene.Get<ItemTypes>().Get(row.item->type).name); });
    return rows;
}

static void DrawItemPaper(
    vox::Scene& scene, const Paper& paper, const PaperStyle& style, glm::ivec2 position, glm::ivec2 size, const PaperTitle& title, const std::vector<ItemRow>& allRows)
{
    auto& ui = scene.Get<vox::Ui>();
    auto& inventory = scene.Get<Inventory>();
    const bool pointed = ui.IsMouseOver(position, size);
    if (pointed) inventory.pointedPaper = paper;

    DrawPaper(scene, style.paper, position, size);
    UpdateTitle(scene, paper, style, position, size, title);
    const std::vector<ItemRow> rows = FindRows(scene, paper, allRows);

    glm::ivec2 row = position + glm::ivec2(0, firstRow);
    if (rows.empty()) WriteText(scene, Font::Hand, row + glm::ivec2(style.left, 0), allRows.empty() ? title.withoutItems : "not found", paleInk);
    const int count = static_cast<int>(rows.size());
    const int shown = std::min(count, (size.y - firstRow - belowRows) / rowHeight);
    const int first = Scroll(scene, inventory.scrolled[paper], pointed, count - shown);
    if (shown < count) DrawScrollBar(scene, row + glm::ivec2(size.x - 12, 3), shown * rowHeight - 6, first, shown, count);
    for (int i = first; i < first + shown; ++i)
    {
        const int carelessly = i * 7 % 4; // nobody writes exactly below the last line
        const bool ringed = IsRinged(scene, rows[i].ref, row, {size.x, rowHeight});
        DrawItem(scene, row + glm::ivec2(style.left + carelessly, 0), *rows[i].item, ringed);
        row.y += rowHeight;
    }
}

// What lies in reach. The oldest first, so the lines don't jump around while he walks
static std::vector<ItemRow> GetGroundRows(vox::Scene& scene)
{
    const vox::Entity player = FindOwnPlayer(scene);
    std::vector<std::pair<vox::NetworkId, ItemRow>> found;
    for (auto [entity, networked, ground] : scene.Each<vox::Networked, GroundItem>())
        if (IsInReach(player, entity)) found.push_back({networked.id, {{entity}, &ground.item}});
    std::sort(found.begin(), found.end(), [](const auto& a, const auto& b) { return a.first < b.first; });

    std::vector<ItemRow> rows;
    for (const auto& [id, row] : found) rows.push_back(row);
    return rows;
}

static std::vector<ItemRow> GetRows(const Container& container, const ContainerPlace& place)
{
    std::vector<ItemRow> rows;
    for (const Item& item : container.items)
    {
        ItemPlace itemPlace{.index = static_cast<std::uint16_t>(rows.size()), .type = item.type, .world = place.world};
        if (place.world == 0) itemPlace.worn = place.worn;
        rows.push_back({{.place = itemPlace}, &item});
    }
    return rows;
}

static std::string GetContainerName(vox::Scene& scene, vox::NetworkId id)
{
    const vox::Entity thing = FindThing(scene, id);
    if (!thing.IsValid()) return "";
    if (thing.Has<Storage>()) return GetStorageType(scene, thing).name;
    return scene.Get<ItemTypes>().Get(thing.Get<GroundItem>().item.type).name;
}

// So wide that no text leaves the paper
static int GetLeastWidth(vox::Scene& scene, const PaperStyle& style, const PaperTitle& title, const std::vector<ItemRow>& rows)
{
    int width = style.left + GetTitleWidth(scene, title.text) + searchWidth + 12 + GetTextWidth(scene, Font::Hand, title.weight) + 15;
    for (const ItemRow& row : rows)
    {
        std::string text = scene.Get<ItemTypes>().Get(row.item->type).name;
        if (row.item->count > 1) text += " x" + std::to_string(row.item->count);
        width = std::max(width, style.left + iconWidth + GetTextWidth(scene, Font::Hand, text) + 20);
    }
    return width;
}

// A paper with these items. It still has to get a position
static PaperWindow CreateItemPaper(
    vox::Scene& scene, const std::string& id, const Paper& paper, const PaperStyle& style, const PaperTitle& title, const std::vector<ItemRow>& rows)
{
    const int lines = std::clamp(static_cast<int>(rows.size()), 1, style.mostRows); // without items it says "empty"
    PaperWindow window;
    window.id = id;
    window.withoutRows = firstRow + belowRows;
    window.size = {style.width, window.withoutRows + lines * rowHeight};
    window.leastSize = {GetLeastWidth(scene, style, title, rows), window.withoutRows + rowHeight};
    window.tape = style.tape;
    window.tilt = style.tilt;
    window.draw = [&scene, paper, style, title, rows](glm::ivec2 position, glm::ivec2 size) { DrawItemPaper(scene, paper, style, position, size, title, rows); };
    return window;
}

static PaperWindow CreateSharedPaper(vox::Scene& scene)
{
    const Paper paper = GetSharedPaper(scene);
    if (paper.kind == Paper::Kind::Ground) return CreateItemPaper(scene, "ground", paper, groundStyle, {"Ground"}, GetGroundRows(scene));

    const std::string name = GetContainerName(scene, paper.container.world);
    const Container* container = FindContainer(GetReach(scene), paper.container);
    if (!container) return CreateItemPaper(scene, "ground", paper, groundStyle, {.text = name, .withoutItems = "..."}, {}); // the message of the server is on its way
    return CreateItemPaper(scene, "ground", paper, groundStyle, {name, GetWeightText(scene.Get<ItemTypes>(), *container)}, GetRows(*container, paper.container));
}

// The sheet on the left: the ground, or the container of the chosen tab.
static void ShowSharedPaper(vox::Scene& scene)
{
    PaperWindow window = CreateSharedPaper(scene);
    window.position = glm::ivec2(margin);
    window.tabsHeight = GetTabsHeight(scene);
    window.leastSize.y = std::max(window.leastSize.y, window.tabsHeight);
    window.draw = [&scene, drawSheet = window.draw](glm::ivec2 position, glm::ivec2 size) {
        UpdateContainerTabs(scene, position + glm::ivec2(size.x, 0));
        drawSheet(position, size);
    };
    ShowPaper(scene, window);
}

static constexpr const char* wornPaperIds[int(WearSlot::Count)] = {"back", "legs", "feet", "head", "torso"}; // in the order of WearSlot

static void ShowPapers(vox::Scene& scene)
{
    const auto& types = scene.Get<ItemTypes>();
    const auto& equipment = scene.Get<Equipment>();
    ShowSharedPaper(scene);

    // What he wears is on the right side, from the top down, in the order in which Grab looks for room.
    // One that he moved away keeps its room there, or the others would jump.
    const int right = scene.Get<vox::Ui>().GetSize().x - margin;
    glm::ivec2 last(right, margin); // the top left corner of the last paper
    int y = margin;
    for (int i = 0; i < int(WearSlot::Count); ++i)
    {
        const std::optional<Item>& worn = equipment.worn[i];
        if (!worn || !worn->container) continue;
        const auto slot = static_cast<WearSlot>(i);
        const PaperStyle& style = slot == WearSlot::Back ? backStyle : clothesStyle;

        const PaperTitle title{types.Get(worn->type).name, GetWeightText(types, *worn->container), {.place = ItemPlace{slot, std::nullopt, worn->type}}};
        PaperWindow window = CreateItemPaper(scene, wornPaperIds[i], {Paper::Kind::Container, {slot}}, style, title, GetRows(*worn->container, {slot}));
        const glm::ivec2 size = GetWindowSize(scene, window);
        last = window.position = {right - size.x, y};
        ShowPaper(scene, window);
        y += size.y + gap;
    }

    // The hands are next to the last one, a bit lower.
    std::vector<ItemRow> inHands;
    if (equipment.hands) inHands.push_back({{.place = ItemPlace{.type = equipment.hands->type}}, &*equipment.hands});
    PaperTitle title{"Hands"};
    if (equipment.hands && types.Get(equipment.hands->type).isBulky) // a tool doesn't count
        title.weight = GetWeightText(GetWeight(types, *equipment.hands)) + " / " + GetWeightText(equipment.maxWeightInHands) + " kg";
    if (const vox::Entity furniture = FindCarried(scene, scene.Get<vox::Client>().GetId()); furniture.IsValid())
        title = {GetStorageType(scene, furniture).name, GetWeightText(equipment.furnitureWeight) + " / " + GetWeightText(equipment.maxWeightInHands) + " kg", {}, ""};
    PaperWindow window = CreateItemPaper(scene, "hands", {Paper::Kind::Hands}, handsStyle, title, inHands);
    window.position = last + glm::ivec2(-GetWindowSize(scene, window).x - gap, 16);
    ShowPaper(scene, window);
}

void ShowContainer(vox::Scene& scene, vox::NetworkId id)
{
    auto& inventory = scene.Get<Inventory>();
    inventory.open = true;
    inventory.openContainer = id;
}

void UpdateInventory(vox::Scene& scene, float)
{
    auto& inventory = scene.Get<Inventory>();
    inventory.pointed = DrawRoundButton(scene, 0, "icon_backpack", Action::OpenInventory, inventory.open);
    if (WasPressed(scene, Action::OpenInventory) || (inventory.pointed && WasClicked(scene))) inventory.open = !inventory.open;
    inventory.pointedItem = {};
    inventory.pointedPaper.reset();
    inventory.pointedTab = {};
    if (!inventory.open)
    {
        inventory.drag.reset();
        inventory.openContainer = 0;
        return;
    }

    ShowPapers(scene);
}
