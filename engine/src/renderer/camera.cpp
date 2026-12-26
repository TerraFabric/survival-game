#include "engine/renderer/camera.h"
#include "engine/renderer/renderer.h"
#include <glm/gtc/matrix_transform.hpp>

glm::mat4 Camera::matrix(glm::vec3 target) const {
    // View: move the world so that the camera is at the origin, looking forward.
    glm::vec3 center = snap(target);
    glm::vec3 back(0, glm::sin(pitch), glm::cos(pitch)); // from the target towards the camera
    glm::mat4 view = glm::lookAt(center + back * 50.0f, center, glm::vec3(0, 1, 0));

    // Projection: the box of the world that fits on the screen.
    float halfWidth = Renderer::width / pixelsPerUnit / 2;
    float halfHeight = Renderer::height / pixelsPerUnit / 2;
    glm::mat4 projection = glm::ortho(-halfWidth, halfWidth, -halfHeight, halfHeight, 0.1f, 100.0f);

    return projection * view;
}

glm::vec3 Camera::snap(glm::vec3 position) const {
    float x = pixelsPerUnit;
    float z = pixelsPerUnit * glm::sin(pitch); // the tilt makes the ground look shorter in z
    return {glm::round(position.x * x) / x, position.y, glm::round(position.z * z) / z};
}
