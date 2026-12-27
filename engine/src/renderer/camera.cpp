#include "engine/renderer/camera.h"
#include "engine/renderer/renderer.h"
#include <algorithm>
#include <glm/gtc/matrix_transform.hpp>

glm::mat4 Camera::matrix(glm::vec3 target, glm::ivec2 pictureSize) const {
    // View: move the world so that the camera is at the origin, looking forward.
    glm::vec3 center = snap(target);
    glm::mat4 view = glm::lookAt(center + back() * 50.0f, center, glm::vec3(0, 1, 0));

    // Projection: the box of the world that fits on the screen.
    float halfWidth = pictureSize.x / pixelsPerUnit / 2;
    float halfHeight = pictureSize.y / pixelsPerUnit / 2;
    glm::mat4 projection = glm::ortho(-halfWidth, halfWidth, -halfHeight, halfHeight, 0.1f, 100.0f);

    return projection * view;
}

float Camera::scale(glm::ivec2 windowSize) const {
    int fit = std::max(1, std::min(windowSize.x / Renderer::width, windowSize.y / Renderer::height));
    return std::max(float(std::min(fit, 2)), fit + zoom); // with less than 2, it would no longer look pixelated
}

// The way back from the screen to the world. Without perspective, every pixel is the same distance on the ground.
glm::vec3 Camera::groundAt(glm::vec2 windowPixel, glm::ivec2 windowSize, glm::vec3 target) const {
    float size = scale(windowSize);
    glm::vec3 middle = snap(target);
    glm::vec2 offset = (windowPixel - glm::vec2(windowSize / 2)) / size / pixelsPerUnit;
    return middle * glm::vec3(1, 0, 1) + right() * offset.x + down() * (offset.y / glm::sin(pitch)); // the tilt again
}

glm::vec2 Camera::windowAt(glm::vec3 position, glm::ivec2 windowSize, glm::vec3 target) const {
    float size = scale(windowSize);
    glm::vec3 offset = position - snap(target);
    glm::vec2 seen(glm::dot(offset, right()), glm::dot(offset, down()) * glm::sin(pitch) - offset.y * glm::cos(pitch)); // higher things are further up
    return glm::vec2(windowSize / 2) + seen * pixelsPerUnit * size;
}

glm::vec3 Camera::back() const { return down() * glm::cos(pitch) + glm::vec3(0, glm::sin(pitch), 0); }
glm::vec3 Camera::right() const { return {glm::cos(yaw), 0, -glm::sin(yaw)}; }
glm::vec3 Camera::down() const { return {glm::sin(yaw), 0, glm::cos(yaw)}; }

glm::vec3 Camera::snap(glm::vec3 position) const {
    float x = pixelsPerUnit;
    float z = pixelsPerUnit * glm::sin(pitch); // the tilt makes the ground look shorter
    return right() * (glm::round(glm::dot(position, right()) * x) / x) + down() * (glm::round(glm::dot(position, down()) * z) / z)
           + glm::vec3(0, position.y, 0);
}
