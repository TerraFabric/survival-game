#include "camera/PlayerCamera.h"

#include "controls/Controls.h"
#include "items/ItemClient.h"
#include "player/PlayerClient.h"

#include <vox/scene/Components.h>
#include <vox/scene/Environment.h>
#include <vox/scene/Raycast.h>
#include <vox/ui/Ui.h>

#include <algorithm>

// While the key is held, the mouse turns the camera to the sides and tilts it up and down.
// A click without moving puts it back.
static void RotateWithMouse(vox::Scene& scene, PlayerCamera& camera)
{
    const float yawPerPixel = glm::radians(0.2f), pitchPerPixel = glm::radians(0.13f);
    const float lowest = glm::radians(25.0f), highest = glm::radians(75.0f);
    const float clickPixels = 5; // a hand is never completely still

    const glm::vec2 mouse = scene.Get<vox::Input>().GetMouse();
    const glm::vec2 moved = mouse - camera.lastMouse;
    camera.lastMouse = mouse;

    if (WasPressed(scene, Action::MoveCamera))
        camera.dragged = 0;
    if (IsDown(scene, Action::MoveCamera))
    {
        camera.dragged += glm::abs(moved.x) + glm::abs(moved.y);
        camera.yawTarget -= moved.x * yawPerPixel; // what is in front moves along with the mouse
        camera.pitchTarget = std::clamp(camera.pitchTarget + moved.y * pitchPerPixel, lowest, highest);
    }
    if (WasReleased(scene, Action::MoveCamera) && camera.dragged < clickPixels)
    {
        const float wholeTurn = glm::radians(360.0f);
        camera.yawTarget = glm::round(camera.yawTarget / wholeTurn) * wholeTurn; // the short way back
        camera.pitchTarget = PlayerCamera::normalPitch;
    }
}

// Goes a part of the way that is left, so it starts fast and slows down at the end.
static void SmoothAngles(PlayerCamera& camera, float seconds)
{
    const float part = 1 - glm::exp(-20 * seconds); // the same on slow and fast computers
    camera.yaw += (camera.yawTarget - camera.yaw) * part;
    camera.pitch += (camera.pitchTarget - camera.pitch) * part;
}

// Each step of the wheel makes the pixels of the picture one window pixel larger or smaller.
static void ZoomWithWheel(vox::Scene& scene, PlayerCamera& camera, float seconds)
{
    const float furthest = -2, closest = 3;
    if (!IsMouseOnPaper(scene)) // there the wheel scrolls
        camera.zoomTarget = std::clamp(camera.zoomTarget + scene.Get<vox::Input>().GetWheel(), furthest, closest);

    const float whole = glm::round(camera.zoomTarget); // a touchpad also makes parts of a step
    const float left = whole - camera.zoom;
    camera.zoom += left * (1 - glm::exp(-15 * seconds));
    if (glm::abs(left) < 0.002f) camera.zoom = whole; // or it would never quite arrive, and the pixels stay uneven
}

// How far the mouse is from the middle of the window: 0 until it comes near an edge, and 1 at the edge.
static float GetEdgePart(vox::Scene& scene)
{
    const float start = 0.35f; // of the way to the edge
    const auto& ui = scene.Get<vox::Ui>();
    const glm::vec2 place = glm::abs(glm::vec2(ui.GetMouse()) / glm::vec2(glm::max(ui.GetSize(), 1)) * 2.0f - 1.0f);
    return std::clamp((std::max(place.x, place.y) - start) / (1 - start), 0.0f, 1.0f);
}

// Where he wants to see more, from our player. 0 if he doesn't hold the key
static glm::vec2 GetWantedAhead(vox::Scene& scene, const PlayerCamera& camera, const PlayerIntent& intent)
{
    const float furthest = 9; // in units
    const auto mouse = intent.looks ? GetMouseOnGround(scene) : std::nullopt;
    if (!mouse) return {0, 0};
    const glm::vec2 way = *mouse - glm::vec2(camera.lookAt.x, camera.lookAt.z); // from the middle of the picture, so it stays the same while the camera moves
    const float length = glm::length(way);
    return length < 0.01f ? glm::vec2(0) : way / length * furthest * GetEdgePart(scene);
}

static void LookAtMyPlayer(vox::Scene& scene, PlayerCamera& camera, float seconds)
{
    for (auto [entity, transform, intent] : scene.Each<vox::Transform, PlayerIntent>()) // only ours has an intent
    {
        camera.ahead += (GetWantedAhead(scene, camera, intent) - camera.ahead) * (1 - glm::exp(-6 * seconds)); // slower than the angles, or it would be a jump
        camera.lookAt = transform.localPosition + glm::vec3(camera.ahead.x, 0, camera.ahead.y);
    }
}

static void Place(vox::Transform& transform, const PlayerCamera& camera)
{
    const glm::vec3 back(glm::sin(camera.yaw) * glm::cos(camera.pitch), // from the player to the camera
        glm::sin(camera.pitch),
        glm::cos(camera.yaw) * glm::cos(camera.pitch));
    transform.localPosition = camera.lookAt + back * camera.distance;
    transform.localRotation = {-camera.pitch, camera.yaw, 0};
}

// System
static void UpdatePlayerCamera(vox::Scene& scene, float seconds)
{
    for (auto [entity, transform, voxCamera, playerCamera] : scene.Each<vox::Transform, vox::Camera, PlayerCamera>())
    {
        RotateWithMouse(scene, playerCamera);
        SmoothAngles(playerCamera, seconds);
        ZoomWithWheel(scene, playerCamera, seconds);
        LookAtMyPlayer(scene, playerCamera, seconds);
        Place(transform, playerCamera);
        voxCamera.zoom = playerCamera.zoom;
    }
}

std::optional<glm::vec2> GetMouseOnGround(vox::Scene& scene)
{
    const auto& ray = scene.Get<vox::MouseRay>();
    if (ray.direction.y >= 0) return {};
    const glm::vec3 place = ray.origin - ray.direction * (ray.origin.y / ray.direction.y);
    return glm::vec2(place.x, place.z);
}

glm::vec2 GetWorldDirection(vox::Scene& scene, glm::vec2 onScreen)
{
    for (auto [entity, camera] : scene.Each<PlayerCamera>()) // only one
    {
        const glm::vec2 right(glm::cos(camera.yaw), -glm::sin(camera.yaw));
        const glm::vec2 down(glm::sin(camera.yaw), glm::cos(camera.yaw));
        return right * onScreen.x + down * onScreen.y;
    }
    return onScreen;
}

void AddPlayerCamera(vox::Scene& scene)
{
    auto camera = scene.CreateEntity();
    camera.Add<vox::Camera>();
    camera.Add<PlayerCamera>();
    scene.Get<vox::Environment>().mainCamera = camera;

    scene.AddSystem("UpdatePlayerCamera", UpdatePlayerCamera);
}
