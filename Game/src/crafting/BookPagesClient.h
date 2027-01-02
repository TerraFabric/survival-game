#pragma once

#include "ui/PaperWindowsClient.h"

#include <vox/scene/Scene.h>

#include <functional>
#include <glm/glm.hpp>
#include <optional>
#include <string>

// What all pages of the notebook share: a list on the left page, and on the right one what is chosen, with a button.

inline constexpr int bookFirstRow = 27;             // below the title, in pixels of the ui
inline constexpr int bookFirstDetail = bookFirstRow + paperRowHeight; // on the right page, below the large picture
inline constexpr int bookBelowRows = 43;            // from the last row to the lower edge, for the button
inline constexpr int bookRightText = 24;            // where the text starts on the right page
inline constexpr int bookIconWidth = 21;            // with the space after it
inline constexpr int bookSignRight = 30;            // from the right edge to where the signs start

struct BookRow
{
    std::string icon;
    std::string text;
    bool possible = true; // or it is pale
    bool chosen = false;
};

struct BookList
{
    std::string title;
    std::string searchName;
    int count = 0; // rows, without those that the search hides
    std::function<BookRow(int)> getRow;
};

// Two pages, and the wire that holds them. page: the size of one
void DrawBookPages(vox::Scene& scene, glm::ivec2 position, glm::ivec2 page);

// On the left page. Returns the row under the mouse, or nothing
std::optional<int> UpdateBookList(vox::Scene& scene, glm::ivec2 page, glm::ivec2 size, const BookList& list, float& scrolled);

// The name of what is chosen, and its picture in large
void DrawBookTitle(vox::Scene& scene, glm::ivec2 page, glm::ivec2 size, const std::string& title, const std::string& icon);

// At the lower edge of the right page. Returns if he clicks on it now
bool UpdateBookButton(vox::Scene& scene, glm::ivec2 page, glm::ivec2 size, const std::string& text, bool enabled);
