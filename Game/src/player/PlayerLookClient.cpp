#include "player/PlayerClient.h"

#include "building/BuildingClient.h"
#include "camera/PlayerCamera.h"
#include "controls/Controls.h"
#include "items/ItemClient.h"
#include "storage/Carry.h"

#include <algorithm>
#include <cmath>

static constexpr float turnSpeed = glm::radians(720.0f); // per second
static constexpr float tooClose = 0.3f; // in units. With the mouse on himself he would spin around

// The key also opens menus and cancels. So it only counts if it went down where it does nothing else, and then until he lets go.
static bool IsLooking(vox::Scene& scene, bool wasLooking)
{
    if (!IsDown(scene, Action::Look)) return false;
    if (!WasPressed(scene, Action::Look)) return wasLooking;
    return !IsPlacing(scene) && !IsMouseOnPaper(scene) && !FindPointedItem(scene).IsValid() && !FindPointedStorage(scene).IsValid() && !FindPointedBlueprint(scene).IsValid();
}

// Nothing if he has no reason to turn
static std::optional<glm::vec2> GetWantedFront(vox::Scene& scene, const PlayerIntent& intent, glm::vec3 position)
{
    if (const vox::Entity furniture = FindOwnPushed(scene); !intent.looks && furniture.IsValid()) return furniture.Get<CarriedBy>().push->offset; // also when he pulls it
    if (!intent.looks) return intent.direction == glm::vec2(0) ? std::nullopt : std::optional(intent.direction);
    const auto mouse = GetMouseOnGround(scene);
    if (!mouse) return {};
    const glm::vec2 way = *mouse - glm::vec2(position.x, position.z);
    return glm::length(way) < tooClose ? std::nullopt : std::optional(way);
}

static float TurnTo(float angle, glm::vec2 front, float step)
{
    const float wholeTurn = glm::radians(360.0f);
    const float left = std::remainder(std::atan2(front.x, front.y) - angle, wholeTurn); // the short way around
    return std::remainder(angle + std::clamp(left, -step, step), wholeTurn);
}

void UpdateLooking(vox::Scene& scene, float seconds)
{
    for (auto [entity, transform, intent] : scene.Each<vox::Transform, PlayerIntent>()) // only our player
    {
        intent.looks = IsLooking(scene, intent.looks);
        if (intent.looks) intent.wantsToRun = false;
        if (const auto front = GetWantedFront(scene, intent, transform.localPosition)) intent.angle = TurnTo(intent.angle, *front, turnSpeed * seconds);
        transform.localRotation.y = intent.angle; // at once, as with the Prediction
    }
}
