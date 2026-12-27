#include "engine/renderer/wind.h"

glm::vec3 windSpeed(const Wind& wind, glm::vec3 place) {
    // The same two waves as windAt in mesh.vert, so what flies follows the waves in the grass.
    float slow = glm::sin(place.x * 0.55f + place.z * 0.25f - wind.time * 1.6f);
    float fast = glm::sin(place.x * 1.7f - place.z * 1.1f - wind.time * 3.1f);
    float gust = 0.35f + 0.6f * slow + 0.25f * fast;
    const glm::vec3 direction(0.91f, 0, 0.41f); // the way the slow wave travels
    return direction * wind.strength * (2.2f + 1.3f * gust);
}
