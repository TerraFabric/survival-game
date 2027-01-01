#pragma once

#include "vox/core/ClientOnly.h"

#include "vox/scene/Scene.h"

#include <glm/glm.hpp>
#include <optional>

namespace vox
{
    // Where a place of the world is on the screen, in pixels of the Ui. The other way around than MouseRay.
    // Nothing if it is behind the camera. It uses where the camera is now, so call it after the camera has moved.
    std::optional<glm::ivec2> GetScreenPosition(Scene& scene, glm::vec3 position);
}