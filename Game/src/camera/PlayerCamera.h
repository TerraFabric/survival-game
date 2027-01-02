#pragma once

#include <vox/scene/Scene.h>

#include <glm/glm.hpp>
#include <optional>

// Component of the camera: it looks at our player from above, and turns around him.
// The mouse changes the targets at once, and the real angles follow them smoothly.
struct PlayerCamera
{
    static constexpr float normalPitch = glm::radians(45.0f);

    glm::vec3 lookAt{0};                // the place in the world in the middle of the picture
    glm::vec2 ahead{0};                 // how far that is from our player, x and z. He looks towards the mouse at the edge of the window
    float yaw = 0;                      // around the player, in radians
    float yawTarget = 0;
    float pitch = normalPitch;          // 0 is from the side, 90 degrees is from straight above
    float pitchTarget = normalPitch;
    float distance = 50;                // changes nothing in an orthographic picture, but it has to be above everything
    float zoom = 0;                     // see vox::Camera
    float zoomTarget = 0;               // steps of the wheel, positive is closer

    glm::vec2 lastMouse{0};             // in pixels, in the last frame
    float dragged = 0;                   // how many pixels the mouse moved since the key went down
};

void AddPlayerCamera(vox::Scene& scene);    // after the players, it follows where ours is now

std::optional<glm::vec2> GetMouseOnGround(vox::Scene& scene); // where it points to, x and z. Nothing if it is above the horizon

// From a direction on the screen (x to the right, y down) to one in the world (x and z).
glm::vec2 GetWorldDirection(vox::Scene& scene, glm::vec2 onScreen);