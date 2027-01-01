#pragma once

#include <vox/scene/Scene.h>

#include <glm/glm.hpp>
#include <map>
#include <string>

// A search in a list, such as the items on a paper. There is a magnifying glass next to the title. After a click on it
// the player writes there instead of the title. In every frame:
//
//     a paper             DrawSearch, and then only the rows for which IsFound is true
//     UpdateSearches      gives what he types to the one that he writes in
//
// It is forgotten when its paper isn't shown anymore, so nothing stays hidden because of an old search.

// Data of the scene
struct Searches
{
    std::map<std::string, std::string> texts; // of those that were shown in the last frame. Empty: he hasn't written anything
    std::string typing;                       // the one that gets the keys. Empty: none
    std::map<std::string, std::string> shown; // in this frame
    bool clicked = false;                     // on one of them in this frame
};

struct SearchLook
{
    bool replacesTitle = false;
    bool pointed = false; // the mouse is on it
};

void AddSearches(vox::Scene& scene); // before all that shows some

// name: each one needs its own. position: of the title. titleWidth: the glass is behind it. width: how much room there is for both
SearchLook DrawSearch(vox::Scene& scene, const std::string& name, glm::ivec2 position, int titleWidth, int width);
inline constexpr int searchWidth = 18; // what the glass needs behind the title

bool IsSearching(vox::Scene& scene, const std::string& name);                          // did he write anything?
bool IsFound(vox::Scene& scene, const std::string& name, const std::string& rowText); // also true without a search

void UpdateSearches(vox::Scene& scene, float seconds); // system, after UpdatePaperWindows
