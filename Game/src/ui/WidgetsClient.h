#pragma once

#include <vox/scene/Scene.h>

#include <glm/glm.hpp>
#include <string>

enum class Action;

// Parts that more than one window has. They only draw and say where the mouse is: what a click does is up to the window.

void DrawTitle(vox::Scene& scene, glm::ivec2 position, std::string title, bool ringed = false); // in capitals, and underlined

int GetTitleWidth(vox::Scene& scene, std::string title);

// Tabs are below each other at the right edge of a paper. Draw them before the paper, it covers a bit of them.
inline constexpr int tabStep = 27;                           // from one to the next
glm::ivec2 GetTabPosition(glm::ivec2 corner, int tab);       // corner: the right upper one of the paper
bool IsTabPointed(vox::Scene& scene, glm::ivec2 position);
void DrawTab(vox::Scene& scene, glm::ivec2 position, const std::string& icon, bool chosen, bool ringed); // the chosen one is yellow and longer

// The same above the upper edge, with a word instead of a picture
inline constexpr glm::ivec2 topTabSize(86, 18); // what can be seen of one
glm::ivec2 GetTopTabPosition(glm::ivec2 corner, int tab); // corner: the left upper one of the paper, or where the first one starts
bool UpdateTopTab(vox::Scene& scene, glm::ivec2 position, const std::string& text, bool chosen); // returns if the mouse is on it

// A small paper that says what a key does, with the key below it. bright: it does it now
inline constexpr int keySignStep = 44;   // from one to the next
inline constexpr int keySignHeight = 62; // from its upper edge to the edge of the window
void DrawKeySign(vox::Scene& scene, glm::ivec2 position, const std::string& icon, Action action, bool bright);

// At the bottom left, with the key of the action below it. place: 0 is the first from the left. Returns if the mouse is on it
bool DrawRoundButton(vox::Scene& scene, int place, const std::string& icon, Action action, bool open);

// Turns a list with the wheel, if the mouse is on it. hidden: how many rows don't fit. Returns the first row to show
int Scroll(vox::Scene& scene, float& scrolled, bool pointed, int hidden);

// A pencil line at the right edge: which part of all rows is shown.
void DrawScrollBar(vox::Scene& scene, glm::ivec2 position, int height, int first, int shown, int count);
