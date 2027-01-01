#include "vox/ui/ScreenPosition.h"

#include "vox/rendering/Renderer.h"
#include "vox/scene/Environment.h"
#include "vox/ui/Ui.h"

namespace vox
{
    std::optional<glm::ivec2> GetScreenPosition(Scene& scene, glm::vec3 position)
    {
        const Entity cameraEntity = scene.Get<Environment>().mainCamera;
        const Ui& ui = scene.Get<Ui>();
        const glm::ivec2 windowSize = ui.GetWindowSize();
        if (!cameraEntity.IsValid() || windowSize.x <= 0 || windowSize.y <= 0) return {}; // it is 0 when the window is minimized

        const Camera& camera = cameraEntity.Get<Camera>();
        const float scale = GetPictureScale(camera, windowSize);
        const glm::ivec2 pictureSize = GetPictureSize(windowSize, scale);

        // From the world to the screen, where everything goes from -1 to 1.
        const glm::mat4 toScreen = camera.GetProjection(pictureSize) * glm::inverse(cameraEntity.GetWorldMatrix());
        const glm::vec4 place = toScreen * glm::vec4(position, 1);
        if (place.w <= 0) return {};

        // From the middle of the window, first in pixels of the picture, then of the window. On the screen y goes up.
        const glm::vec2 fromMiddle = glm::vec2(place) / place.w * glm::vec2(1, -1) * (glm::vec2(pictureSize) / 2.0f) * scale;
        return glm::ivec2(glm::floor((glm::vec2(windowSize / 2) + fromMiddle) / static_cast<float>(ui.GetScale())));
    }
}