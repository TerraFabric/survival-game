#include "sight/Sight.h"

#include "building/Building.h"
#include "building/BuildingTypes.h"
#include "player/PlayerClient.h"
#include "skills/SkillTypes.h"
#include "skills/Skills.h"

#include <vox/physics/Collision.h>
#include <vox/scene/Components.h>
#include <vox/scene/Environment.h>

#include <algorithm>
#include <cmath>
#include <limits>

// Rays go from him to all sides, and each one remembers how far it gets. The engine gets them as a FieldOfView, and makes the picture darker
// where they don't reach. That happens on the graphics card, for each pixel.

static constexpr int rayCount = 1440;    // 4 for each degree
static constexpr float furthest = 60;    // in units. What is further away isn't in the picture, so it blocks nothing
static constexpr float leastHeight = 1.8f;    // in units. He sees over what is lower, such as a fence, or through it, such as a well
static constexpr float softAngle = glm::radians(35.0f); // at both sides of what he sees, it gets dark over so much. With less, the edge jumps from frame to frame
static constexpr float startAhead = 0.4f;     // in units. What he sees starts at his face, so far from his middle
static constexpr float wholeTurn = glm::radians(360.0f);

// A box that he can't see through, from above
struct Blocker
{
    glm::vec2 middle{0}; // x and z, from him
    glm::vec2 right{1, 0}, forward{0, 1}; // where its sides point to, 1 long
    glm::vec2 half{0};   // of its size
};

// How much of the wall is open for the eyes, in units. A door has colliders only beside it, so it needs nothing here
static float GetWindowWidth(vox::Scene& scene, vox::Entity entity)
{
    if (!entity.Has<Building>() || !entity.Get<Building>().opening) return 0;
    const BuildingType* opening = scene.Get<BuildingTypes>().Find(*entity.Get<Building>().opening);
    return opening && opening->shape == BuildingShape::Window ? opening->size.x : 0;
}

static std::vector<Blocker> FindBlockers(vox::Scene& scene, glm::vec2 eyes)
{
    std::vector<Blocker> blockers;
    for (auto [entity, collider] : scene.Each<vox::Collider>())
    {
        if (collider.height < leastHeight) continue;
        const glm::mat4 world = entity.GetWorldMatrix();
        const glm::vec2 size = collider.shape == vox::Collider::Shape::Box ? collider.size : glm::vec2(collider.radius * 2);
        const Blocker whole{glm::vec2(world[3].x, world[3].z) - eyes, {world[0].x, world[0].z}, {world[2].x, world[2].z}, size * 0.5f};
        if (glm::length(whole.middle) - glm::length(whole.half) > furthest) continue;

        const float window = GetWindowWidth(scene, entity);
        if (window == 0)
        {
            blockers.push_back(whole);
            continue;
        }
        const float part = (size.x - window) / 2; // on each side of the window
        for (float side : {-0.5f, 0.5f})
        {
            Blocker beside = whole;
            beside.middle += whole.right * side * (size.x - part);
            beside.half.x = part / 2;
            blockers.push_back(beside);
        }
    }
    return blockers;
}

// Where the ray comes out of it again, so what blocks it is seen as a whole. Infinity if it doesn't hit it
static float GetWayThrough(const Blocker& blocker, glm::vec2 ray)
{
    constexpr float infinity = std::numeric_limits<float>::infinity();
    constexpr float noGap = 0.01f; // in units. Or a ray could slip through between two walls
    const glm::vec2 middle(glm::dot(blocker.middle, blocker.right), glm::dot(blocker.middle, blocker.forward));
    const glm::vec2 way(glm::dot(ray, blocker.right), glm::dot(ray, blocker.forward));
    float in = 0, out = infinity;
    for (int i = 0; i < 2; ++i)
    {
        const float half = blocker.half[i] + noGap;
        if (std::abs(way[i]) < 0.0001f) // along this side, so it never gets closer
        {
            if (std::abs(middle[i]) > half) return infinity;
            continue;
        }
        const float toMiddle = middle[i] / way[i], part = half / std::abs(way[i]);
        in = std::max(in, toMiddle - part);
        out = std::min(out, toMiddle + part);
    }
    return in > 0 && in < out ? out : infinity; // in is 0 if he is in it himself, then he sees through
}

static float GetRayAngle(int number) { return (static_cast<float>(number) + 0.5f) / rayCount * wholeTurn - wholeTurn / 2; }

// From -180 to 180 degrees, as GetFront, to the number of a ray
static int GetRayNumber(float angle)
{
    return static_cast<int>((angle / wholeTurn + 1.5f) * rayCount) % rayCount; // one turn more, so it is never below 0
}

// How far each one gets, in units, in the order of FieldOfView::rays
static std::vector<float> SendRays(const std::vector<Blocker>& blockers)
{
    std::vector<float> rays(rayCount, std::numeric_limits<float>::infinity());
    for (const Blocker& blocker : blockers)
    {
        // Only the rays that point towards it
        const float distance = glm::length(blocker.middle), radius = glm::length(blocker.half) + 0.1f;
        const float side = distance > radius ? std::asin(radius / distance) : wholeTurn / 2;
        const int first = GetRayNumber(std::atan2(blocker.middle.x, blocker.middle.y) - side);
        const int count = std::min(static_cast<int>(2 * side / wholeTurn * rayCount) + 2, rayCount);
        for (int i = 0; i < count; ++i)
        {
            const int number = (first + i) % rayCount;
            rays[number] = std::min(rays[number], GetWayThrough(blocker, GetFront(GetRayAngle(number))));
        }
    }
    return rays;
}

// System
static void UpdateSight(vox::Scene& scene, float)
{
    const std::uint16_t perception = scene.Get<SkillTypes>().GetNumber("perception");
    for (auto [entity, transform, intent] : scene.Each<vox::Transform, PlayerIntent>()) // only our player
    {
        const Sight sight = GetSight(scene.Get<Skills>().GetLevel(perception));
        auto& view = scene.Get<vox::Environment>().fieldOfView;
        view.eyes = {transform.localPosition.x, transform.localPosition.z};
        view.rays = SendRays(FindBlockers(scene, view.eyes));
        view.front = GetFront(intent.angle);
        view.startAhead = startAhead;
        view.angle = sight.angle;
        view.softAngle = softAngle;
        view.elsewhere = sight.elsewhere;
    }
}

void AddSightToClient(vox::Scene& scene)
{
    scene.AddSystem("UpdateSight", UpdateSight);
}
