#include "crafting/RecipeBookClient.h"

#include "controls/Controls.h"
#include "crafting/CraftClient.h"
#include "needs/Needs.h"
#include "skills/Skills.h"
#include "storage/Storage.h"
#include "storage/StorageTypes.h"
#include "task/TaskClient.h"
#include "ui/ArtClient.h"
#include "ui/PaperWindowsClient.h"
#include "ui/SearchClient.h"
#include "ui/WidgetsClient.h"

#include <vox/ui/Ui.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <sstream>
#include <variant>
#include <vector>

static constexpr glm::ivec2 bookSize(428, 270); // in pixels of the ui, until he resizes it
static constexpr int leastPageWidth = 180;
static constexpr int roomBelow = 63;            // for the round buttons
static constexpr int firstRow = 27;             // below the title
static constexpr int rowHeight = paperRowHeight;
static constexpr int firstDetail = firstRow + rowHeight; // on the right page, below the large picture
static constexpr int belowRows = 43;            // from the last row to the lower edge, for the button
static constexpr int leftText = 18;             // where the text starts on the left page
static constexpr int rightText = 24;            // and on the right one
static constexpr int iconWidth = 21;            // with the space after it
static constexpr int signRight = 30;            // from the right edge to where the signs start
static constexpr glm::ivec2 buttonSize(74, 23); // as large as its picture
static constexpr int progressWidth = 48;        // as long as the pencil line can be
static constexpr const char* searchName = "recipes";
static constexpr glm::vec4 redPencil(0.70f, 0.18f, 0.14f, 1);
static constexpr glm::vec4 yellowMarker(0.91f, 0.72f, 0.23f, 0.55f);

static std::string Capitalize(std::string text)
{
    if (!text.empty()) text[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(text[0])));
    return text;
}

// Such as "Planks x4"
static std::string GetTitle(const Recipe& recipe)
{
    const int count = recipe.makes.front().count;
    return Capitalize(recipe.name) + (count > 1 ? " x" + std::to_string(count) : "");
}

static std::string GetIcon(vox::Scene& scene, const Recipe& recipe)
{
    return GetIconName(scene.Get<ItemTypes>().Get(recipe.makes.front().type));
}

// Where he goes for it: the furniture at which he opened the book, if this is made there
static CraftTarget GetTarget(vox::Scene& scene, const Recipe& recipe)
{
    const vox::Entity furniture = scene.Get<RecipeBook>().furniture;
    if (!furniture.IsValid() || GetStorageType(scene, furniture).station != recipe.station) return {};
    return {.station = furniture};
}

static bool IsPossible(vox::Scene& scene, const Recipe& recipe)
{
    return FindMissingParts(scene, recipe, GetTarget(scene, recipe)).IsEmpty();
}

// Is he making it now, or on his way to it?
static bool IsOrdered(vox::Scene& scene, std::uint16_t recipe)
{
    for (auto [entity, queue] : scene.Each<TaskQueue>()) // only our player
        for (const Task& task : queue.tasks)
            if (const auto* craft = std::get_if<CraftTask>(&task); craft && craft->recipe == recipe) return true;
    return false;
}

// By its name, or by what it needs. So "nails" finds everything that he can make with them
static bool IsSearched(vox::Scene& scene, const Recipe& recipe)
{
    if (IsFound(scene, searchName, recipe.name)) return true;
    return std::any_of(recipe.needs.begin(), recipe.needs.end(), [&](const RecipePart& part) { return IsFound(scene, searchName, scene.Get<ItemTypes>().Get(part.type).name); });
}

// What is on the left page, as places in Recipes. What he can make comes first
static std::vector<std::uint16_t> FindRecipes(vox::Scene& scene)
{
    const std::vector<Recipe>& recipes = scene.Get<Recipes>().GetAll();
    const std::optional<std::string>& station = scene.Get<RecipeBook>().station;
    std::vector<std::uint16_t> found;
    for (std::size_t i = 0; i < recipes.size(); ++i)
        if ((!station || recipes[i].station == *station) && IsSearched(scene, recipes[i])) found.push_back(static_cast<std::uint16_t>(i));
    std::stable_partition(found.begin(), found.end(), [&](std::uint16_t i) { return IsPossible(scene, recipes[i]); });
    return found;
}

void OpenRecipeBook(vox::Scene& scene, vox::Entity furniture)
{
    auto& book = scene.Get<RecipeBook>();
    book.open = true;
    book.furniture = furniture;
    book.station.reset();
    book.scrolled = 0;
    if (furniture.IsValid()) book.station = GetStorageType(scene, furniture).station;
}

static void UpdateTab(vox::Scene& scene, glm::ivec2 position, const std::string& icon, const std::optional<std::string>& station)
{
    auto& book = scene.Get<RecipeBook>();
    const bool pointed = IsTabPointed(scene, position);
    if (pointed) ClaimMouse(scene);
    if (pointed && WasClicked(scene))
    {
        book.station = station;
        book.scrolled = 0;
    }
    DrawTab(scene, position, icon, book.station == station, pointed);
}

// More than one type can be the same station, such as all water sources. They share a tab
static bool IsFirstOfStation(vox::Scene& scene, const StorageType& type)
{
    return scene.Get<StorageTypes>().FindStation(type.station) == &type;
}

// All recipes, what is made by hand, and one tab for each station
static int CountTabs(vox::Scene& scene)
{
    const std::vector<StorageType>& types = scene.Get<StorageTypes>().GetAll();
    return 2 + static_cast<int>(std::count_if(types.begin(), types.end(), [&](const StorageType& type) { return IsFirstOfStation(scene, type); }));
}

static void UpdateTabs(vox::Scene& scene, glm::ivec2 corner)
{
    UpdateTab(scene, GetTabPosition(corner, 0), "icon_craft_small", std::nullopt);
    UpdateTab(scene, GetTabPosition(corner, 1), "icon_hands_small", "");
    int tab = 2;
    for (const StorageType& type : scene.Get<StorageTypes>().GetAll())
        if (IsFirstOfStation(scene, type)) UpdateTab(scene, GetTabPosition(corner, tab++), type.icon, type.station);
}

// Returns if the mouse is on it
static bool DrawRecipe(vox::Scene& scene, glm::ivec2 row, int pageWidth, const Recipe& recipe, bool chosen)
{
    const bool pointed = scene.Get<vox::Ui>().IsMouseOver(row, {pageWidth, rowHeight});
    const glm::ivec2 text = row + glm::ivec2(leftText + iconWidth, 0);
    const std::string title = GetTitle(recipe);
    const int width = GetTextWidth(scene, Font::Hand, title);

    if (chosen) scene.Get<vox::Ui>().Box(text + glm::ivec2(-3, 4), {width + 6, 13}, yellowMarker);
    DrawPicture(scene, GetIcon(scene, recipe), row + glm::ivec2(leftText, 2));
    WriteText(scene, Font::Hand, text, title, IsPossible(scene, recipe) ? ink : paleInk);
    if (!pointed) return false;
    ClaimMouse(scene);
    DrawRing(scene, text, {width, rowHeight});
    return true;
}

// Returns the recipe under the mouse, or nothing
static std::optional<std::uint16_t> UpdateList(vox::Scene& scene, glm::ivec2 page, glm::ivec2 size, const std::vector<std::uint16_t>& found)
{
    auto& book = scene.Get<RecipeBook>();
    const std::string title = "Crafting";
    const glm::ivec2 titlePosition = page + glm::ivec2(leftText, 4);
    if (!DrawSearch(scene, searchName, titlePosition, GetTitleWidth(scene, title), size.x - 2 * leftText).replacesTitle) DrawTitle(scene, titlePosition, title);

    const int count = static_cast<int>(found.size());
    const int shown = std::min(count, (size.y - firstRow - belowRows) / rowHeight);
    const int first = Scroll(scene, book.scrolled, scene.Get<vox::Ui>().IsMouseOver(page, size), count - shown);
    if (shown < count) DrawScrollBar(scene, page + glm::ivec2(size.x - 14, firstRow + 3), shown * rowHeight - 6, first, shown, count);

    std::optional<std::uint16_t> pointed;
    glm::ivec2 row = page + glm::ivec2(0, firstRow);
    for (int i = first; i < first + shown; ++i)
    {
        if (DrawRecipe(scene, row, size.x, scene.Get<Recipes>().GetAll()[found[i]], found[i] == book.chosen)) pointed = found[i];
        row.y += rowHeight;
    }
    if (count == 0) WriteText(scene, Font::Hand, row + glm::ivec2(leftText, 0), IsSearching(scene, searchName) ? "not found" : "nothing yet", paleInk);
    return pointed;
}

// A red cross at the right edge, for what is missing
static void DrawCross(vox::Scene& scene, glm::ivec2 row, int pageWidth)
{
    DrawPicture(scene, "sign_no", row + glm::ivec2(pageWidth - signRight, 6));
}

// A material, which gets used up. Only these have a picture, and how many there are, such as "30 / 10"
static void DrawMaterial(vox::Scene& scene, glm::ivec2 row, int pageWidth, const RecipePart& part, int has)
{
    const ItemType& type = scene.Get<ItemTypes>().Get(part.type);
    const bool enough = has >= part.count;
    const std::string amount = std::to_string(has) + " / " + std::to_string(part.count);
    DrawPicture(scene, GetIconName(type), row + glm::ivec2(rightText + 2, 2));
    WriteText(scene, Font::Hand, row + glm::ivec2(rightText + 2 + iconWidth, 0), type.name, ink);
    WriteText(scene, Font::Hand, row + glm::ivec2(pageWidth - signRight - 7 - GetTextWidth(scene, Font::Hand, amount), 0), amount, enough ? softInk : redPencil);
    if (!enough) DrawCross(scene, row, pageWidth);
}

// Something that has to be true, but isn't used up
struct Condition
{
    std::string text;
    bool missing = false;
};

static std::vector<Condition> GetConditions(vox::Scene& scene, const Recipe& recipe, const MissingParts& missing)
{
    std::vector<Condition> conditions;
    if (!recipe.station.empty()) conditions.push_back({"At a " + recipe.station, missing.station});
    if (!recipe.tool.empty()) conditions.push_back({"Tool for " + recipe.tool, missing.tool});
    if (recipe.level > 0)
    {
        const std::string has = " (you have " + std::to_string(scene.Get<Skills>().GetLevel(*recipe.skill)) + ")";
        conditions.push_back({GetNeededLevel(scene, recipe) + (missing.level ? has : ""), missing.level});
    }
    return conditions;
}

// A note below the materials: what is missing is red
static void DrawCondition(vox::Scene& scene, glm::ivec2 row, int pageWidth, const Condition& condition)
{
    WriteText(scene, Font::Hand, row + glm::ivec2(rightText, 0), condition.text, condition.missing ? redPencil : softInk);
    if (condition.missing) DrawCross(scene, row, pageWidth);
}

// In pencil, across an empty row
static void DrawDashes(vox::Scene& scene, glm::ivec2 row, int pageWidth)
{
    for (int x = rightText; x < pageWidth - signRight + 8; x += 7) scene.Get<vox::Ui>().Box(row + glm::ivec2(x, 8), {4, 1}, softInk);
}

static std::string GetSecondsText(float seconds)
{
    std::ostringstream text;
    const float rounded = std::round(seconds * 10) / 10; // his skill makes it something like 4.6428
    text << rounded << (rounded == 1 ? " second" : " seconds");
    return text.str();
}

// How long it takes, and while he does something how far he is
static void DrawTime(vox::Scene& scene, glm::ivec2 position, float seconds)
{
    const auto progress = GetTaskProgress(scene);
    WriteText(scene, Font::Hand, position, progress ? progress->text : GetSecondsText(seconds), softInk);
    if (!progress) return;
    scene.Get<vox::Ui>().Box(position + glm::ivec2(0, 20), {progressWidth, 1}, {glm::vec3(ink), 0.25f});
    DrawPencilLine(scene, position + glm::ivec2(0, 19), static_cast<int>(progress->part * progressWidth));
}

static void UpdateMakeButton(vox::Scene& scene, glm::ivec2 position, std::uint16_t number, bool possible)
{
    const bool ordered = IsOrdered(scene, number); // another click would start it again
    const bool enabled = possible && !ordered;
    const bool pointed = scene.Get<vox::Ui>().IsMouseOver(position, buttonSize);
    const std::string text = ordered ? "CRAFTING" : "CRAFT";
    const int width = GetTextWidth(scene, Font::Marker, text);
    const glm::ivec2 textPosition = position + glm::ivec2((buttonSize.x - width) / 2, 1);

    if (pointed) ClaimMouse(scene);
    DrawPaper(scene, enabled ? "button_make" : "button_pale", position, buttonSize);
    WriteText(scene, Font::Marker, textPosition, text, enabled ? ink : paleInk);
    if (!enabled || !pointed) return;
    DrawRing(scene, textPosition, {width, rowHeight});
    if (WasClicked(scene)) OrderCraft(scene, number, GetTarget(scene, scene.Get<Recipes>().GetAll()[number]));
}

// How many rows the right page needs, so the book is never too small for a recipe
static int CountRows(vox::Scene& scene, const Recipe& recipe)
{
    const int conditions = static_cast<int>(GetConditions(scene, recipe, {}).size());
    return static_cast<int>(recipe.needs.size()) + (conditions == 0 ? 0 : 1 + conditions);
}

static void UpdateDetails(vox::Scene& scene, glm::ivec2 page, glm::ivec2 size, std::uint16_t number)
{
    const Recipe& recipe = scene.Get<Recipes>().GetAll()[number];
    const MissingParts missing = FindMissingParts(scene, recipe, GetTarget(scene, recipe));
    DrawTitle(scene, page + glm::ivec2(rightText, 4), GetTitle(recipe));
    DrawPicture(scene, GetIcon(scene, recipe), page + glm::ivec2(size.x - 48, 4), 2);

    glm::ivec2 row = page + glm::ivec2(0, firstDetail);
    for (std::size_t i = 0; i < recipe.needs.size(); ++i)
    {
        DrawMaterial(scene, row, size.x, recipe.needs[i], missing.has[i]);
        row.y += rowHeight;
    }
    const std::vector<Condition> conditions = GetConditions(scene, recipe, missing);
    if (!conditions.empty()) DrawDashes(scene, row, size.x);
    for (const Condition& condition : conditions)
    {
        row.y += rowHeight;
        DrawCondition(scene, row, size.x, condition);
    }

    const int bottom = size.y - belowRows;
    DrawTime(scene, page + glm::ivec2(rightText, bottom), GetSeconds(scene, scene.Get<Skills>(), scene.Get<Moods>(), CraftTask{number}));
    UpdateMakeButton(scene, page + glm::ivec2(size.x - buttonSize.x - 22, bottom - 4), number, missing.IsEmpty());
}

// Two pages, and the wire that holds them
static void DrawPages(vox::Scene& scene, glm::ivec2 position, glm::ivec2 page)
{
    DrawPaper(scene, "page_left", position, page);
    DrawPaper(scene, "page_right", position + glm::ivec2(page.x, 0), page);
    for (int y = 10; y < page.y - 12; y += 12) DrawPicture(scene, "wire", position + glm::ivec2(page.x - 5, y));
}

static void UpdateBook(vox::Scene& scene, glm::ivec2 position, glm::ivec2 size)
{
    auto& book = scene.Get<RecipeBook>();
    const glm::ivec2 page(size.x / 2, size.y);
    UpdateTabs(scene, position + glm::ivec2(2 * page.x, 0));
    DrawPages(scene, position, page);

    const std::vector<std::uint16_t> found = FindRecipes(scene);
    if (!found.empty() && std::find(found.begin(), found.end(), book.chosen) == found.end()) book.chosen = found.front(); // another tab
    const std::optional<std::uint16_t> pointed = UpdateList(scene, position, page, found);
    if (pointed && WasClicked(scene)) book.chosen = *pointed;
    if (!found.empty()) UpdateDetails(scene, position + glm::ivec2(page.x, 0), page, pointed.value_or(book.chosen)); // a look without a click
}

static void ShowBook(vox::Scene& scene)
{
    int rows = 1;
    for (const Recipe& recipe : scene.Get<Recipes>().GetAll()) rows = std::max(rows, CountRows(scene, recipe));
    const glm::ivec2 room = scene.Get<vox::Ui>().GetSize() - bookSize;

    PaperWindow window;
    window.id = "recipes";
    window.position = {room.x / 2, std::max((room.y - roomBelow) / 2, 12)};
    window.size = bookSize;
    window.withoutRows = firstRow + belowRows;
    window.leastSize = {2 * leastPageWidth, window.withoutRows + (rows + 1) * rowHeight};
    window.tabsHeight = GetTabPosition({0, 0}, CountTabs(scene)).y;
    window.tape = "tape1";
    window.tapePlace = 0.25f; // not on the wire
    window.draw = [&scene](glm::ivec2 position, glm::ivec2 size) { UpdateBook(scene, position, size); };
    ShowPaper(scene, window);
}

// System: opens and closes the RecipeBook, and shows its paper
static void UpdateRecipeBook(vox::Scene& scene, float)
{
    auto& book = scene.Get<RecipeBook>();
    book.pointed = DrawRoundButton(scene, 1, "icon_craft", Action::OpenRecipes, book.open);
    if (WasPressed(scene, Action::OpenRecipes) || (book.pointed && WasClicked(scene)))
    {
        if (book.open)
            book.open = false;
        else
            OpenRecipeBook(scene);
    }
    if (book.open) ShowBook(scene);
}

void AddRecipeBook(vox::Scene& scene)
{
    scene.Add<RecipeBook>();
    scene.AddSystem(UpdateRecipeBook);
}
