#pragma once
#include "mouse_use.h"
#include <engine/scene/behavior.h>
#include <glm/glm.hpp>

// On the camera: keeps the player in the middle of the screen, and lets the mouse move the camera around him.
class PlayerCamera : public Behavior {
public:
    PlayerCamera(entt::entity player, const MouseUse& mouse) : player(player), mouse(mouse) {}

private:
    void lateUpdate(float seconds) override; // when the player has moved, or the camera would be a frame behind
    void zoom(float seconds);
    void turn(float seconds);
    void follow(float seconds);
    void showChoice(); // close by and next to the page, while he chooses how he looks

    entt::entity player;
    const MouseUse& mouse;
    bool choosing = false;
    bool holding = false; // the key that turns it
    float height = -1000; // of what it looks at, which follows his feet. This low until the first time
    float moved = 0;      // window pixels, since the key went down
    glm::vec2 lastMouse{0};
};

glm::vec3 wayOnScreen(const entt::registry& registry, glm::vec2 way); // from right and down on the screen to the world
