#pragma once
#include "camera_control.h"
#include <glm/glm.hpp>

// On the camera: keeps the player in the middle of the screen, and lets the mouse move the camera around him.
class PlayerCamera : public CameraControl {
public:
    PlayerCamera(entt::entity player, const MouseUse& mouse) : CameraControl(mouse), player(player) {}

private:
    void lateUpdate(float seconds) override; // when the player has moved, or the camera would be a frame behind
    void follow(float seconds);
    void showChoice(); // close by and next to the page, while he chooses how he looks

    entt::entity player;
    bool choosing = false;
    float height = -1000; // of what it looks at, which follows his feet. This low until the first time
};

glm::vec3 wayOnScreen(const entt::registry& registry, glm::vec2 way); // from right and down on the screen to the world
