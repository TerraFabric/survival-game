#pragma once
#include <entt/entt.hpp>
#include <glm/glm.hpp>

class Input;
class InventoryScreen;
class Renderer;
class CraftScreen;
class SiteScreen;

// The mouse in the world: outlines the item, building or blueprint under it, and opens it with a left click.
// A right click on a building is about the building itself, to take it apart.
class WorldPointer {
public:
    // With overUi, the mouse belongs to the interface, and the world doesn't react.
    void update(const entt::registry& registry, entt::entity player, const Input& input, InventoryScreen& inventory, CraftScreen& craft,
                SiteScreen& site, bool overUi);
    void render(Renderer& renderer, const entt::registry& registry) const;

private:
    entt::entity pointed = entt::null;
    bool inReach = false;
    bool showName = false;
    glm::ivec2 screen{0}, mouse{0}; // in UI pixels
};
