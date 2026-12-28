#pragma once
#include "shared/commands.h"
#include <entt/entt.hpp>
#include <glm/glm.hpp>
#include <optional>

class Input;
class InventoryScreen;
class Renderer;
class CraftScreen;
class SiteScreen;
class BuildingMenu;

// The item, building, tree and so on that the mouse points at, or null. Without isBuilding, only buildings that someone can use.
entt::entity findUnderMouse(const entt::registry& registry, const Input& input, bool isBuilding);

// The mouse in the world: outlines the item, tree, building or blueprint under it (a body only gets its name), and opens it with a left click.
// A right click opens a menu with everything that can be done with it. For an item, it is the same as in the inventory. When something is too far away, the player walks there first.
class WorldPointer {
public:
    // Walls, floors, fences and other buildings that nobody can use only react while he is building, so they aren't in the way.
    // With overUi, the mouse belongs to the interface, and the world doesn't react.
    // Returns what the player wants to start with a click, such as chopping a tree, or walking to a crate.
    std::optional<Task> update(const entt::registry& registry, entt::entity player, const Input& input, InventoryScreen& inventory,
                               CraftScreen& craft, SiteScreen& site, BuildingMenu& buildingMenu, bool isBuilding, bool overUi);
    // Opens the window that belongs to this thing, which has to be in reach.
    void open(const entt::registry& registry, entt::entity player, entt::entity thing, InventoryScreen& inventory, CraftScreen& craft, SiteScreen& site) const;
    void render(Renderer& renderer, const entt::registry& registry) const;
    bool usesRightClick() const { return forRightClick; } // what is under the mouse does something with it

private:
    entt::entity pointed = entt::null;
    bool inReach = false;
    bool showName = false;
    bool forRightClick = false;
    std::string problem; // why a tree can't be chopped, or a plant can't be picked
    glm::ivec2 screen{0}, mouse{0}; // in UI pixels
};
