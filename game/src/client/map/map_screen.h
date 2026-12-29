#pragma once
#include "client/ui/panel.h"
#include "map_picture.h"
#include <entt/entt.hpp>

struct Transform;

// The window with the map of the world, and where we are on it. We see it from the same side as the world. Other players are only on it while they are close enough for our game to know them.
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
    DioramaView view() const;
    void drawLegend(Ui& ui) const;
    void drawPerson(Ui& ui, const Transform& transform, glm::vec4 color, const std::string& name) const;

    Panel panel{{60, 30}}; // next to the buttons
    MapPicture picture;
    const Texture* shown = nullptr; // what it drew this frame

    int zoom = 1;         // 0 is the closest
    float yaw = 0;        // the same as the one of our camera
    glm::vec3 middle{0};  // the place in the world that is in the middle of it
    bool follows = true;  // the player, until someone drags it
    bool dragging = false;
    glm::vec3 grabbed{0}; // the place in the world that is under the mouse
};
