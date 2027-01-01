#include "player/PlayerClient.h"

#include "controls/Controls.h"
#include "camera/PlayerCamera.h"

static glm::vec2 ReadDirection(vox::Scene& scene)
{
    glm::vec2 direction(0);
    if (IsDown(scene, Action::Right)) direction.x += 1;
    if (IsDown(scene, Action::Left)) direction.x -= 1;
    if (IsDown(scene, Action::Down)) direction.y += 1; // towards the camera
    if (IsDown(scene, Action::Up)) direction.y -= 1;
    if (direction == glm::vec2(0)) return direction;
    return GetWorldDirection(scene, glm::normalize(direction)); // normalized, or walking diagonally would be faster
}

void ReadPlayerIntent(vox::Scene& scene, float)
{
    for (auto [entity, intent] : scene.Each<PlayerIntent>())
        intent.direction = ReadDirection(scene);
}