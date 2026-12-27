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

int Camera::smallestScale(glm::vec2 windowSize) const {
    if (mapSize == glm::vec2(0)) return 1;
    // The map in pixels, without the extra one that keepOnMap leaves on each side.
    glm::vec2 map = mapSize * pixelsPerUnit * glm::vec2(1, glm::sin(pitch)) - 2.0f;
    glm::vec2 scale = glm::ceil(windowSize / map);
    return int(glm::max(1.0f, glm::max(scale.x, scale.y)));
}

float Camera::scale(glm::ivec2 windowSize) const {
    int fit = std::max(1, std::min(windowSize.x / Renderer::width, windowSize.y / Renderer::height));
    return std::max(float(smallestScale(windowSize)), fit + zoom);
}

// The way back from the screen to the world. Without perspective, every pixel is the same distance on the ground.
glm::vec3 Camera::groundAt(glm::vec2 windowPixel, glm::ivec2 windowSize, glm::vec3 target) const {
    float size = scale(windowSize);
    glm::vec3 middle = snap(keepOnMap(target, glm::vec2(windowSize) / size));
    glm::vec2 offset = (windowPixel - glm::vec2(windowSize / 2)) / size / pixelsPerUnit;
    return {middle.x + offset.x, 0, middle.z + offset.y / glm::sin(pitch)}; // the tilt again
}

glm::vec2 Camera::windowAt(glm::vec3 position, glm::ivec2 windowSize, glm::vec3 target) const {
    float size = scale(windowSize);
    glm::vec3 offset = position - snap(keepOnMap(target, glm::vec2(windowSize) / size));
    glm::vec2 seen(offset.x, offset.z * glm::sin(pitch) - offset.y * glm::cos(pitch)); // higher things are further up
    return glm::vec2(windowSize / 2) + seen * pixelsPerUnit * size;
}

glm::vec3 Camera::back() const { return {0, glm::sin(pitch), glm::cos(pitch)}; }

glm::vec3 Camera::keepOnMap(glm::vec3 target, glm::vec2 viewSize) const {
    if (mapSize == glm::vec2(0)) return target;
    // How far we see from the middle, in units. One pixel extra, because matrix() rounds to a whole pixel.
    glm::vec2 seen = (viewSize / 2.0f + 1.0f) / pixelsPerUnit;
    seen.y /= glm::sin(pitch); // the tilt makes the ground look shorter in z, so we see more of it
    glm::vec2 limit = glm::max(mapSize / 2.0f - seen, 0.0f); // 0 if the map is smaller than the view
    target.x = glm::clamp(target.x, -limit.x, limit.x);
    target.z = glm::clamp(target.z, -limit.y, limit.y);
    return target;
}

glm::vec3 Camera::snap(glm::vec3 position) const {
    float x = pixelsPerUnit;
    float z = pixelsPerUnit * glm::sin(pitch); // the tilt makes the ground look shorter in z
    return {glm::round(position.x * x) / x, position.y, glm::round(position.z * z) / z};
}
