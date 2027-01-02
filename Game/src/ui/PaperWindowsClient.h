#pragma once

#include <vox/scene/Scene.h>

#include <glm/glm.hpp>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <vector>

// Papers that the player can move, resize and put on top of each other. In every frame:
//
//     the inventory and the recipes    ShowPaper: this one is open, this is where it belongs, and how to draw it
//     UpdatePaperWindows               finds the one under the mouse, moves it, and draws all of them from the back to the front
//
// Only the one in front gets the mouse: for the others nobody is there. He takes a paper at its tape, or anywhere where
// nothing else can be clicked, and resizes it at the lower right corner. A right click on one of these two puts it back.

inline constexpr int paperRowHeight = 20; // the same as the blue lines. Papers only grow by whole rows

struct Rectangle
{
    glm::ivec2 position;
    glm::ivec2 size;
};

// An open paper, in pixels of the ui
struct PaperWindow
{
    std::string id;           // in the file with the places of the papers
    glm::ivec2 position{0};   // while the player hasn't moved it
    glm::ivec2 size{0};       // while he hasn't resized it
    glm::ivec2 leastSize{0};
    int withoutRows = 0;      // how high it would be without any row
    int tabsHeight = 0;       // of the tabs at its right edge. 0: it has none
    std::optional<Rectangle> tabsAbove; // those above its upper edge, from its corner
    std::string tape;         // its picture
    float tapePlace = 0.5f;   // 0 is at the left edge, 1 at the right one
    float tilt = 0;
    std::function<void(glm::ivec2 position, glm::ivec2 size)> draw;
};

// Where the player put a paper. Nothing: where it belongs
struct PaperPlace
{
    std::optional<glm::ivec2> position; // its upper corner. Counted from the right edge of the window if fromRight, so it stays there in a larger window
    bool fromRight = false;
    std::optional<glm::ivec2> size;
};

// What the mouse is doing with a paper
struct PaperGrab
{
    std::string id;
    bool resizes = false; // or it moves
    glm::ivec2 offset{0}; // from the mouse to the corner that follows it
};

// Data of the scene
struct PaperWindows
{
    std::vector<PaperWindow> shown;           // in this frame
    std::vector<Rectangle> drawn;             // where they are since the last UpdatePaperWindows
    std::vector<std::string> order;           // the last one is in front
    std::map<std::string, PaperPlace> places; // kept in a file
    std::optional<PaperGrab> grab;
    std::map<std::string, float> peeled; // how far the tape of each paper is off, from 0 to 1
    bool pointed = false; // the mouse is on one of them, so it isn't on the world
    bool claimed = false; // see ClaimMouse
};

void AddPaperWindows(vox::Scene& scene); // before all that shows some

void ShowPaper(vox::Scene& scene, PaperWindow window);                        // in every frame in which it is open
glm::ivec2 GetWindowSize(vox::Scene& scene, const PaperWindow& window);       // the one that he chose, or its own
void ClaimMouse(vox::Scene& scene); // while drawing a paper: a click here is for something on it, so it doesn't move the paper

// For a short text above our player: the same position, or below the papers in the middle of the window if one of them is there.
glm::ivec2 MoveOffPapers(vox::Scene& scene, glm::ivec2 position); // the middle of its lower edge

void UpdatePaperWindows(vox::Scene& scene, float seconds); // system, after all ShowPaper
