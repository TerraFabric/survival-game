#pragma once
#include "client/ui/panel.h"
#include "map_picture.h"
#include <engine/renderer/texture.h>
#include <entt/entt.hpp>
#include <memory>

struct Transform;

// The window with the map of the world, and where we are on it. Other players are only on it while they are close enough for our game to know them.
// It can be dragged, and the wheel zooms.
class MapScreen {
public:
    void toggle();
    void update(const entt::registry& registry, entt::entity player, const Input& input, bool covered);
    void render(Ui& ui, const entt::registry& registry, entt::entity player) const;
    bool isOpen() const { return panel.open; }
    bool hasMouse() const { return panel.hasMouse() || (panel.open && dragging); }

private:
    Rect area() const; // of the map in the window
    Rect findButton() const;
    glm::ivec2 corner() const; // the top left one of what it shows, in pixels from the middle of the world
    void drawLegend(Ui& ui) const;
    void drawPerson(Ui& ui, const Transform& transform, glm::vec4 color, const std::string& name) const;

    Panel panel{{60, 30}}; // next to the buttons
    MapPicture picture;
    std::unique_ptr<Texture> shown; // the part of it that we see
    glm::ivec2 shownCorner{0};
    int shownZoom = -1;

    int zoom = 1;
    glm::vec2 middle{0};  // of what it shows, in x and z
    bool follows = true;  // the player, until someone drags it
    bool dragging = false;
    glm::vec2 grabbed{0}; // the place in the world that is under the mouse
};
