#include "items/ItemClient.h"

#include "controls/Controls.h"
#include "items/Containers.h"
#include "items/Equipment.h"
#include "items/ItemTypes.h"
#include "storage/StorageClient.h"
#include "storage/StorageTypes.h"
#include "ui/ArtClient.h"

#include <vox/ui/Ui.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <iomanip>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

static constexpr int margin = 12;    // to the edge of the window
static constexpr int gap = 14;       // between two papers
static constexpr int firstRow = 27;  // below the title
static constexpr int rowHeight = 20; // the same as the blue lines of the lined paper
static constexpr int iconWidth = 21; // with the space after it

// Each place where things are is a paper of its own, and we know it by its look.
struct PaperStyle
{
    const char* paper;
    const char* tape;
    float tilt;
    int width;
    int left;     // where the text starts
    int mostRows; // it scrolls if there are more. All papers together fit into the smallest window
    int leastHeight = 0;
};

static constexpr PaperStyle handsStyle{"paper_card", "tape4", -0.05f, 112, 12, 1};
static constexpr PaperStyle backStyle{"paper_lined", "tape1", -0.02f, 196, 25, 8};
static constexpr PaperStyle groundStyle{"paper_ground", "tape2", 0.025f, 180, 16, 12};
static constexpr PaperStyle clothesStyle{"paper_crumpled", "tape5", 0.045f, 136, 12, 3};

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

static glm::ivec2 GetPaperSize(const PaperStyle& style, const std::vector<ItemRow>& rows)
{
    const int lines = std::clamp(static_cast<int>(rows.size()), 1, style.mostRows); // without items it says "empty"
    return {style.width, std::max(firstRow + lines * rowHeight + 15, style.leastHeight)};
}

static void DrawTitle(vox::Scene& scene, glm::ivec2 position, std::string title, bool ringed)
{
    for (char& letter : title) letter = static_cast<char>(std::toupper(static_cast<unsigned char>(letter)));
    WriteText(scene, Font::Marker, position, title, ink);
    const int width = GetTextWidth(scene, Font::Marker, title);
    DrawUnderline(scene, position + glm::ivec2(-3, 18), width + 6);
    if (ringed) DrawRing(scene, position, {width, rowHeight});
}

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
    if (pointed) inventory.pointedItem = item;
    if (const ItemRef& inMenu = scene.Get<ItemMenu>().item; inMenu.IsValid()) return inMenu == item;
    return inventory.IsDragging() ? inventory.drag->item == item : pointed;
}

// What a paper says above its items
struct PaperTitle
{
    std::string text;
    std::string weight;
    ItemRef item; // what the title itself is about: something that he wears. None for the others
    const char* withoutItems = "empty";
};

// Turns the paper with the wheel, if the mouse is on it. Returns the first row to show
static int Scroll(vox::Scene& scene, const Paper& paper, bool pointed, int hidden)
{
    float& scrolled = scene.Get<Inventory>().scrolled[paper];
    if (pointed) scrolled -= scene.Get<vox::Input>().GetWheel();
    scrolled = std::clamp(scrolled, 0.0f, static_cast<float>(hidden)); // also if there are fewer items now
    return static_cast<int>(std::round(scrolled));
}

// A pencil line at the right edge: which part of all rows is shown.
static void DrawScrollBar(vox::Scene& scene, glm::ivec2 position, int height, int first, int shown, int count)
{
    auto& ui = scene.Get<vox::Ui>();
    ui.Box(position, {2, height}, {glm::vec3(ink), 0.15f});
    ui.Box(position + glm::ivec2(0, height * first / count), {2, height * shown / count}, softInk);
}

static void DrawItemPaper(
    vox::Scene& scene, const Paper& paper, const PaperStyle& style, glm::ivec2 position, const PaperTitle& title, const std::vector<ItemRow>& rows)
{
    auto& ui = scene.Get<vox::Ui>();
    auto& inventory = scene.Get<Inventory>();
    const glm::ivec2 size = GetPaperSize(style, rows);
    ui.SetTilt(position + size / 2, style.tilt);
    const bool pointed = ui.IsMouseOver(position, size);
    if (pointed) inventory.pointedPaper = paper;

    DrawPaper(scene, style.paper, position, size);
    DrawPicture(scene, style.tape, position + glm::ivec2(size.x / 2 - 14, -6));
    bool titleRinged = title.item.IsValid() && IsRinged(scene, title.item, position, {size.x, firstRow});
    const bool isNewPlace = inventory.IsDragging() && !IsOn(inventory.drag->item, paper);
    if (isNewPlace && pointed && !FindProblem(scene, inventory.drag->item, paper)) titleRinged = true; // it would go here
    DrawTitle(scene, position + glm::ivec2(style.left, 4), title.text, titleRinged);
    WriteText(scene, Font::Hand, position + glm::ivec2(size.x - 15 - GetTextWidth(scene, Font::Hand, title.weight), 6), title.weight, softInk);

    glm::ivec2 row = position + glm::ivec2(0, firstRow);
    if (rows.empty()) WriteText(scene, Font::Hand, row + glm::ivec2(style.left, 0), title.withoutItems, paleInk);
    const int count = static_cast<int>(rows.size());
    const int shown = std::min(count, style.mostRows);
    const int first = Scroll(scene, paper, pointed, count - shown);
    if (shown < count) DrawScrollBar(scene, row + glm::ivec2(size.x - 12, 3), shown * rowHeight - 6, first, shown, count);
    for (int i = first; i < first + shown; ++i)
    {
        const int carelessly = i * 7 % 4; // nobody writes exactly below the last line
        const bool ringed = IsRinged(scene, rows[i].ref, row, {size.x, rowHeight});
        DrawItem(scene, row + glm::ivec2(style.left + carelessly, 0), *rows[i].item, ringed);
        row.y += rowHeight;
    }
    ui.ResetTilt();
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

// The sheet on the left: the ground, or the container of the chosen tab.
static void DrawSharedPaper(vox::Scene& scene)
{
    const glm::ivec2 position(margin);
    PaperStyle style = groundStyle;
    style.leastHeight = GetTabsHeight(scene);
    UpdateContainerTabs(scene, position + glm::ivec2(style.width, 0));

    const Paper paper = GetSharedPaper(scene);
    if (paper.kind == Paper::Kind::Ground)
    {
        DrawItemPaper(scene, paper, style, position, {"Ground"}, GetGroundRows(scene));
        return;
    }
    const std::string name = GetContainerName(scene, paper.container.world);
    const Container* container = FindContainer(GetReach(scene), paper.container);
    if (container && scene.Get<OpenContainer>().known)
        DrawItemPaper(scene, paper, style, position, {name, GetWeightText(scene.Get<ItemTypes>(), *container)}, GetRows(*container, paper.container));
    else
        DrawItemPaper(scene, paper, style, position, {.text = name, .withoutItems = "..."}, {}); // the answer of the server is on its way
}

static void DrawPapers(vox::Scene& scene)
{
    const auto& types = scene.Get<ItemTypes>();
    const auto& equipment = scene.Get<Equipment>();
    DrawSharedPaper(scene);

    // What he wears is on the right side, from the top down, in the order in which Grab looks for room.
    const int right = scene.Get<vox::Ui>().GetSize().x - margin;
    glm::ivec2 last(right, margin); // the top left corner of the last paper
    int y = margin;
    for (int i = 0; i < int(WearSlot::Count); ++i)
    {
        const std::optional<Item>& worn = equipment.worn[i];
        if (!worn || !worn->container) continue;
        const auto slot = static_cast<WearSlot>(i);
        const PaperStyle& style = slot == WearSlot::Back ? backStyle : clothesStyle;

        const std::vector<ItemRow> rows = GetRows(*worn->container, {slot});
        const PaperTitle title{types.Get(worn->type).name, GetWeightText(types, *worn->container), {.place = ItemPlace{slot, std::nullopt, worn->type}}};
        last = {right - style.width, y};
        DrawItemPaper(scene, {Paper::Kind::Container, {slot}}, style, last, title, rows);
        y += GetPaperSize(style, rows).y + gap;
    }

    // The hands are next to the last one, a bit lower.
    std::vector<ItemRow> inHands;
    if (equipment.hands) inHands.push_back({{.place = ItemPlace{.type = equipment.hands->type}}, &*equipment.hands});
    DrawItemPaper(scene, {Paper::Kind::Hands}, handsStyle, last + glm::ivec2(-handsStyle.width - gap, 16), {"Hands"}, inHands);
}

void ShowContainer(vox::Scene& scene, vox::NetworkId id)
{
    scene.Get<Inventory>().open = true;
    LookInto(scene, id);
}

void UpdateInventory(vox::Scene& scene, float)
{
    auto& inventory = scene.Get<Inventory>();
    if (WasPressed(scene, Action::OpenInventory)) inventory.open = !inventory.open;
    inventory.pointed = UpdateInventoryButton(scene);
    inventory.pointedItem = {};
    inventory.pointedPaper.reset();
    inventory.pointedTab = {};
    if (!inventory.open)
    {
        inventory.drag.reset();
        LookInto(scene, 0);
        return;
    }

    DrawPapers(scene);
    if (inventory.pointedPaper) inventory.pointed = true;
    UpdateDrag(scene); // last, so the picture at the mouse is in front
}
