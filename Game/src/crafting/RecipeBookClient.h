#pragma once

#include <vox/scene/Scene.h>

#include <cstdint>
#include <optional>
#include <string>

// A notebook with all recipes: the list on the left page, and what the chosen one needs on the right page.

// Data of the scene
struct RecipeBook
{
    bool open = false;
    bool pointed = false;               // the mouse is on its button, so it isn't on the world
    bool building = false;              // the tab above it: what he can build, instead of recipes
    std::uint16_t chosen = 0;           // its place in Recipes
    std::uint16_t chosenBuilding = 0;   // and in BuildingTypes
    std::optional<std::string> station; // the tab: only what is made there, or by hand if it is empty. Nothing: all recipes
    vox::Entity furniture;              // he opened it at this station, maybe from far away. He goes there to make something
    float scrolled = 0;                 // how many rows are above the first one that is shown
};

void OpenRecipeBook(vox::Scene& scene, vox::Entity furniture = {});

void AddRecipeBook(vox::Scene& scene); // before the items, they draw all papers
