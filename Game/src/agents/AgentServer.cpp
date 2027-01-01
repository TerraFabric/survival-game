#include <vox/network/Handshake.h>
#include <vox/scene/Scene.h>
#include <GameConfig.h>
#include "agents/zombie/Zombie.h"
#include "Agent.h"

glm::vec2 StepToward(const glm::vec2 position, const glm::vec2 target, const float speed, float stopDistance)
{
    const glm::vec2 difference = target - position;
    const float distance = glm::length(difference);

    if (distance <= stopDistance)
    {
        return glm::vec2{0.0f, 0.0f};
    }

    const glm::vec2 direction = difference / distance;
    return direction * speed * tickSeconds;
}
