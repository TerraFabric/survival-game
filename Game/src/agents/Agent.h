#pragma once
#include <glm/glm.hpp>
#include "GameConfig.h"

glm::vec2 StepToward(const glm::vec2 position, const glm::vec2 target, const float speed, float stopDistance);
