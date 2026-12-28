#pragma once
#include <entt/entt.hpp>

// So we can see our player inside of a house: hides the roof and the storeys above him, and cuts off the walls between him and the camera.
// It changes Model::visibleTo and Animator::hidden. Call it in every frame, after animatePlayers.
void cutAway(entt::registry& registry, entt::entity player);

float visibleTo(const entt::registry& registry, entt::entity thing); // the height in the world where it is cut off

// On something that is only here to be seen, and belongs to another entity. It is cut off in the same way, and gone when that is gone.
struct PartOf {
    entt::entity whole;
};
void updateParts(entt::registry& registry); // cutAway also does this
