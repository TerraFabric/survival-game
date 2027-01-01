#include "crafting/BookPagesClient.h"

#include "items/ItemClient.h"
#include "ui/ArtClient.h"
#include "ui/SearchClient.h"
#include "ui/WidgetsClient.h"

#include <vox/ui/Ui.h>

#include <algorithm>

static constexpr int leftText = 18;             // where the text starts on the left page
static constexpr int rowHeight = paperRowHeight;
static constexpr glm::ivec2 buttonSize(74, 23); // as large as its picture
static constexpr glm::vec4 yellowMarker(0.91f, 0.72f, 0.23f, 0.55f);

void DrawBookPages(vox::Scene& scene, glm::ivec2 position, glm::ivec2 page)
{
    DrawPaper(scene, "page_left", position, page);
    DrawPaper(scene, "page_right", position + glm::ivec2(page.x, 0), page);
    for (int y = 10; y < page.y - 12; y += 12) DrawPicture(scene, "wire", position + glm::ivec2(page.x - 5, y));
}

// Returns if the mouse is on it
static bool DrawRow(vox::Scene& scene, glm::ivec2 position, int pageWidth, const BookRow& row)
{
    const bool pointed = scene.Get<vox::Ui>().IsMouseOver(position, {pageWidth, rowHeight});
    const glm::ivec2 text = position + glm::ivec2(leftText + bookIconWidth, 0);
    const int width = GetTextWidth(scene, Font::Hand, row.text);

    if (row.chosen) scene.Get<vox::Ui>().Box(text + glm::ivec2(-3, 4), {width + 6, 13}, yellowMarker);
    DrawPicture(scene, row.icon, position + glm::ivec2(leftText, 2));
    WriteText(scene, Font::Hand, text, row.text, row.possible ? ink : paleInk);
    if (!pointed) return false;
    ClaimMouse(scene);
    DrawRing(scene, text, {width, rowHeight});
    return true;
}

std::optional<int> UpdateBookList(vox::Scene& scene, glm::ivec2 page, glm::ivec2 size, const BookList& list, float& scrolled)
{
    const glm::ivec2 titlePosition = page + glm::ivec2(leftText, 4);
    if (!DrawSearch(scene, list.searchName, titlePosition, GetTitleWidth(scene, list.title), size.x - 2 * leftText).replacesTitle) DrawTitle(scene, titlePosition, list.title);

    const int shown = std::min(list.count, (size.y - bookFirstRow - bookBelowRows) / rowHeight);
    const int first = Scroll(scene, scrolled, scene.Get<vox::Ui>().IsMouseOver(page, size), list.count - shown);
    if (shown < list.count) DrawScrollBar(scene, page + glm::ivec2(size.x - 14, bookFirstRow + 3), shown * rowHeight - 6, first, shown, list.count);

    std::optional<int> pointed;
    glm::ivec2 row = page + glm::ivec2(0, bookFirstRow);
    for (int i = first; i < first + shown; ++i)
    {
        if (DrawRow(scene, row, size.x, list.getRow(i))) pointed = i;
        row.y += rowHeight;
    }
    if (list.count == 0) WriteText(scene, Font::Hand, row + glm::ivec2(leftText, 0), IsSearching(scene, list.searchName) ? "not found" : "nothing yet", paleInk);
    return pointed;
}

void DrawBookTitle(vox::Scene& scene, glm::ivec2 page, glm::ivec2 size, const std::string& title, const std::string& icon)
{
    DrawTitle(scene, page + glm::ivec2(bookRightText, 4), title);
    DrawPicture(scene, icon, page + glm::ivec2(size.x - 48, 4), 2);
}

bool UpdateBookButton(vox::Scene& scene, glm::ivec2 page, glm::ivec2 size, const std::string& text, bool enabled)
{
    const glm::ivec2 position = page + glm::ivec2(size.x - buttonSize.x - 22, size.y - bookBelowRows - 4);
    const bool pointed = scene.Get<vox::Ui>().IsMouseOver(position, buttonSize);
    const int width = GetTextWidth(scene, Font::Marker, text);
    const glm::ivec2 textPosition = position + glm::ivec2((buttonSize.x - width) / 2, 1);

    if (pointed) ClaimMouse(scene);
    DrawPaper(scene, enabled ? "button_make" : "button_pale", position, buttonSize);
    WriteText(scene, Font::Marker, textPosition, text, enabled ? ink : paleInk);
    if (!enabled || !pointed) return false;
    DrawRing(scene, textPosition, {width, rowHeight});
    return WasClicked(scene);
}
