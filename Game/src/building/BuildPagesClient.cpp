#include "building/BuildingClient.h"

#include "building/BuildingTypes.h"
#include "crafting/BookPagesClient.h"
#include "crafting/RecipeBookClient.h"
#include "items/ItemClient.h"
#include "items/ItemTypes.h"
#include "ui/ArtClient.h"
#include "ui/SearchClient.h"
#include "skills/SkillTypes.h"

#include <algorithm>
#include <string>
#include <vector>

static constexpr const char* searchName = "buildings";

// By its name, or by what it needs
static bool IsSearched(vox::Scene& scene, const BuildingType& type)
{
    if (IsFound(scene, searchName, type.name)) return true;
    return std::any_of(type.needs.begin(), type.needs.end(), [&](const RecipePart& part) { return IsFound(scene, searchName, scene.Get<ItemTypes>().Get(part.type).name); });
}

static std::vector<std::uint16_t> FindTypes(vox::Scene& scene)
{
    const std::vector<BuildingType>& types = scene.Get<BuildingTypes>().GetAll();
    std::vector<std::uint16_t> found;
    for (std::size_t i = 0; i < types.size(); ++i)
        if (IsSearched(scene, types[i])) found.push_back(static_cast<std::uint16_t>(i));
    return found;
}

static void DrawMaterial(vox::Scene& scene, glm::ivec2 row, int pageWidth, const RecipePart& part)
{
    const ItemType& type = scene.Get<ItemTypes>().Get(part.type);
    const std::string amount = std::to_string(part.count);
    DrawPicture(scene, GetIconName(type), row + glm::ivec2(bookRightText + 2, 2));
    WriteText(scene, Font::Hand, row + glm::ivec2(bookRightText + 2 + bookIconWidth, 0), type.name, ink);
    WriteText(scene, Font::Hand, row + glm::ivec2(pageWidth - bookSignRight - 7 - GetTextWidth(scene, Font::Hand, amount), 0), amount, softInk);
}

// What he needs but doesn't use up
static std::vector<std::string> GetConditions(vox::Scene& scene, const BuildingType& type)
{
    std::vector<std::string> conditions;
    if (IsOpening(type)) conditions.push_back("In a built wall");
    for (const std::string& tool : type.tools) conditions.push_back("Tool for " + tool);
    if (type.level > 0) conditions.push_back(scene.Get<SkillTypes>().Get(type.skill).name + " " + std::to_string(type.level));
    return conditions;
}

static void UpdateDetails(vox::Scene& scene, glm::ivec2 page, glm::ivec2 size, std::uint16_t number)
{
    const BuildingType& type = scene.Get<BuildingTypes>().GetAll()[number];
    DrawBookTitle(scene, page, size, type.name, type.icon);

    glm::ivec2 row = page + glm::ivec2(0, bookFirstDetail);
    for (const RecipePart& part : type.needs)
    {
        DrawMaterial(scene, row, size.x, part);
        row.y += paperRowHeight;
    }
    for (const std::string& condition : GetConditions(scene, type))
    {
        WriteText(scene, Font::Hand, row + glm::ivec2(bookRightText, 0), condition, softInk);
        row.y += paperRowHeight;
    }
    if (!UpdateBookButton(scene, page, size, "PLACE", true)) return;
    StartPlacing(scene, number);
    scene.Get<RecipeBook>().open = false; // or he couldn't see where he places it
}

void UpdateBuildPages(vox::Scene& scene, glm::ivec2 position, glm::ivec2 page)
{
    auto& book = scene.Get<RecipeBook>();
    const std::vector<std::uint16_t> found = FindTypes(scene);
    if (!found.empty() && std::find(found.begin(), found.end(), book.chosenBuilding) == found.end()) book.chosenBuilding = found.front(); // the search hides it

    BookList list{"Building", searchName, static_cast<int>(found.size())};
    list.getRow = [&](int i) {
        const BuildingType& type = scene.Get<BuildingTypes>().GetAll()[found[i]];
        return BookRow{type.icon, type.name, true, found[i] == book.chosenBuilding};
    };
    const std::optional<int> pointed = UpdateBookList(scene, position, page, list, book.scrolled);
    if (pointed && WasClicked(scene)) book.chosenBuilding = found[*pointed];
    if (!found.empty()) UpdateDetails(scene, position + glm::ivec2(page.x, 0), page, pointed ? found[*pointed] : book.chosenBuilding); // a look without a click
}
