#include "roads.h"
#include "map_things.h"
#include "shared/plants.h"
#include "shared/trees.h"
#include <algorithm>
#include <engine/scene/components.h>

// Which way a smooth curve goes at a point. The closer neighbor counts more, or the curve would swing out when points are at different distances.
static glm::vec2 directionAt(const std::vector<glm::vec2>& points, size_t i) {
    if (i == 0) return glm::normalize(points[1] - points[0]);
    if (i + 1 == points.size()) return glm::normalize(points[i] - points[i - 1]);
    const glm::vec2 from = points[i] - points[i - 1], to = points[i + 1] - points[i];
    const float before = glm::length(from), after = glm::length(to);
    return (from / before * after + to / after * before) / (before + after);
}

// A Hermite curve: from one point to the other, with the direction at both.
static glm::vec2 between(glm::vec2 a, glm::vec2 fromA, glm::vec2 b, glm::vec2 toB, float t) {
    const float t2 = t * t, t3 = t2 * t;
    return (2 * t3 - 3 * t2 + 1) * a + (t3 - 2 * t2 + t) * fromA + (3 * t2 - 2 * t3) * b + (t3 - t2) * toB;
}

std::vector<glm::vec2> wayThrough(const std::vector<glm::vec2>& points, bool curved) {
    if (!curved || points.size() < 3) return points;
    const float step = 2; // units
    std::vector<glm::vec2> way;
    for (size_t i = 0; i + 1 < points.size(); ++i) {
        const glm::vec2 a = points[i], b = points[i + 1];
        const float length = glm::distance(a, b);
        const int steps = std::max(int(length / step), 1);
        for (int j = 0; j < steps; ++j) way.push_back(between(a, directionAt(points, i) * length, b, directionAt(points, i + 1) * length, float(j) / float(steps)));
    }
    way.push_back(points.back());
    return way;
}

float halfWidth(const Road& road) { return road.width / 2 + road.sidewalkWidth; }

static bool isBehind(glm::vec2 end, glm::vec2 before, glm::vec2 place, float distance) {
    return glm::distance(place, end) < 1.5f * distance && glm::dot(place - end, end - before) > 0;
}

// Is a place this close to this piece of the way? The way ends straight, but its bends are round.
static bool isOnPiece(const std::vector<glm::vec2>& way, size_t piece, glm::vec2 place, float distance) {
    const bool isRing = way.front() == way.back(); // then it has no ends
    if (!isRing && (isBehind(way.front(), way[1], place, distance) || isBehind(way.back(), way[way.size() - 2], place, distance))) return false;
    const glm::vec2 from = way[piece], along = way[piece + 1] - from;
    const float far = glm::dot(place - from, along) / glm::dot(along, along); // 0 at its start, 1 at its end
    return glm::distance(place, from + glm::clamp(far, 0.0f, 1.0f) * along) <= distance;
}

template <typename Inside>
static void paintWay(entt::registry& registry, const std::vector<glm::vec2>& way, GroundId id, float distance, Inside isInside) {
    for (size_t i = 0; i + 1 < way.size(); ++i)
        paintWhere(registry, id, glm::min(way[i], way[i + 1]) - distance, glm::max(way[i], way[i + 1]) + distance,
                   [&](glm::vec2 place, GroundId now) { return isInside(now) && isOnPiece(way, i, place, distance); });
}

// The middle of each stroke, with its angle and length.
struct Stroke {
    glm::vec3 position;
    float angle, length;
};
static std::vector<Stroke> strokesOf(const std::vector<glm::vec2>& way, bool dashed) {
    const float length = dashed ? 3.0f : 2.0f, each = dashed ? 6.0f : 2.0f; // units, and one begins after so many
    std::vector<float> until{0}; // how far each point is along the way
    for (size_t i = 0; i + 1 < way.size(); ++i) until.push_back(until.back() + glm::distance(way[i], way[i + 1]));
    auto at = [&](float far) {
        const size_t next = std::clamp<size_t>(std::upper_bound(until.begin(), until.end(), far) - until.begin(), 1, way.size() - 1);
        return glm::mix(way[next - 1], way[next], (far - until[next - 1]) / (until[next] - until[next - 1]));
    };
    std::vector<Stroke> strokes;
    for (float start = (each - length) / 2; start < until.back(); start += each) {
        const glm::vec2 from = at(start), to = at(std::min(start + length, until.back())), middle = (from + to) / 2.0f;
        if (from == to) continue;
        strokes.push_back({{middle.x, 0, middle.y}, glm::atan(from.y - to.y, to.x - from.x), glm::distance(from, to)});
    }
    return strokes;
}

void layRoad(entt::registry& registry, const Road& road, const std::vector<glm::vec2>& way) {
    if (way.size() < 2) return;
    std::vector<Stroke> strokes;
    if (road.line != Road::None) strokes = strokesOf(way, road.line == Road::Dashed);
    std::erase_if(strokes, [&](const Stroke& stroke) { // before there is a new road: what is there now is another one
        const glm::vec3 half = stroke.length / 2 * glm::vec3(glm::cos(stroke.angle), 0, -glm::sin(stroke.angle));
        return groundAt(registry, stroke.position - half) == road.ground || groundAt(registry, stroke.position) == road.ground || groundAt(registry, stroke.position + half) == road.ground;
    });
    if (road.sidewalkWidth > 0) paintWay(registry, way, road.sidewalk, halfWidth(road), [&](GroundId now) { return now != road.ground; });
    paintWay(registry, way, road.ground, road.width / 2, [](GroundId) { return true; });
    for (const Stroke& stroke : strokes) addRoadLine(registry, stroke.position, stroke.angle, stroke.length);
}

void clearWay(entt::registry& registry, const std::vector<glm::vec2>& way, float distance) {
    std::vector<entt::entity> found;
    for (auto [entity, transform] : registry.view<const Transform>().each()) {
        if (!registry.any_of<Tree, Plant>(entity)) continue;
        for (size_t i = 0; i + 1 < way.size(); ++i)
            if (isOnPiece(way, i, {transform.position.x, transform.position.z}, distance)) {
                found.push_back(entity);
                break;
            }
    }
    for (entt::entity entity : found) removeThing(registry, entity);
}
