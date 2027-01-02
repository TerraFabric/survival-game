#include "sight/Sight.h"

#include "building/Building.h"
#include "building/BuildingTypes.h"
#include "player/PlayerClient.h"
#include "skills/SkillTypes.h"
#include "skills/Skills.h"
#include "storage/Carry.h"

#include <vox/physics/Collision.h>
#include <vox/scene/Components.h>
#include <vox/scene/Environment.h>

#include <algorithm>
#include <cmath>
#include <limits>

// Rays go from him to all sides, and each one remembers how far it gets. The engine gets them as a FieldOfView, and makes the picture darker
// where they don't reach. That happens on the graphics card, for each pixel.
// Other players disappear there. That is decided here, with the same rays: it is one question for each of them, and not for each pixel.

static constexpr int rayCount = 1440;    // 4 for each degree
static constexpr float furthest = 60;    // in units. What is further away isn't in the picture, so it blocks nothing
static constexpr float leastHeight = 1.8f;    // in units. He sees over what is lower, such as a fence, or through it, such as a well
static constexpr float softAngle = glm::radians(35.0f); // at both sides of what he sees, it gets dark over so much. With less, the edge jumps from frame to frame
static constexpr float startAhead = 0.4f;     // in units. What he sees starts at his face, so far from his middle
static constexpr float fadeSeconds = 0.15f;  // until another player has appeared or disappeared
static constexpr float sideOfBody = 0.4f;    // in units. Who looks out behind a wall with so much of himself is seen
static constexpr float wholeTurn = glm::radians(360.0f);

// A box that he can't see through, from above
struct Blocker
{
    glm::vec2 middle{0}; // x and z, from him
    glm::vec2 right{1, 0}, forward{0, 1}; // where its sides point to, 1 long
    glm::vec2 half{0};   // of its size
};

// Component of the other players: how solid they are in our picture, from 0 to 1
struct Visibility
{
    float part = 1;
};

// How much of the wall is open for the eyes, in units. A door has colliders of its own, so it needs nothing here
static float GetWindowWidth(vox::Scene& scene, vox::Entity entity)
{
    if (!entity.Has<Building>() || !entity.Get<Building>().opening) return 0;
    const BuildingType* opening = scene.Get<BuildingTypes>().Find(*entity.Get<Building>().opening);
    return opening && opening->shape == BuildingShape::Window ? opening->size.x : 0;
}

static std::vector<Blocker> FindBlockers(vox::Scene& scene, glm::vec2 eyes)
{
    std::vector<Blocker> blockers;
    const vox::Entity pushed = FindOwnPushed(scene); // he looks past it, or he would see nothing with a wardrobe in front of him
    for (auto [entity, collider] : scene.Each<vox::Collider>())
    {
        if (collider.height < leastHeight || entity == pushed) continue;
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

static bool CanSeePlace(const vox::FieldOfView& view, glm::vec2 place)
{
    const glm::vec2 way = place - view.eyes, fromStart = way - view.front * view.startAhead;
    const float distance = glm::length(way);
    if (glm::dot(view.front, fromStart) < std::cos(view.angle / 2) * glm::length(fromStart)) return false; // beside or behind him
    return distance <= view.rays[GetRayNumber(std::atan2(way.x, way.y))];
}

// The middle of someone, or one of his two sides
static bool CanSeeBody(const vox::FieldOfView& view, glm::vec2 place)
{
    const glm::vec2 way = place - view.eyes;
    const float distance = glm::length(way);
    if (distance == 0) return true; // in the same place
    const glm::vec2 side = glm::vec2(-way.y, way.x) / distance * sideOfBody;
    return CanSeePlace(view, place) || CanSeePlace(view, place - side) || CanSeePlace(view, place + side);
}

// Him and everything on him, such as his face and what he holds
static void SetVisiblePart(vox::Entity entity, float part)
{
    if (entity.Has<vox::MeshRenderer>())
    {
        entity.Get<vox::MeshRenderer>().color.a = part;
        entity.SetEnabled<vox::MeshRenderer>(part > 0); // or his outline and his shadow would stay
    }
    for (vox::Entity child : entity.GetChildren()) SetVisiblePart(child, part);
}

// System
static void HideUnseenPlayers(vox::Scene& scene, float seconds)
{
    const auto& view = scene.Get<vox::Environment>().fieldOfView;
    if (view.rays.empty()) return; // our own player isn't there yet
    for (auto [entity, player] : scene.Each<Player>())
    {
        if (entity.Has<PlayerIntent>()) continue; // our own
        const glm::vec3 position = entity.GetWorldPosition();
        const float wanted = CanSeeBody(view, {position.x, position.z}) ? 1.0f : 0.0f;
        if (!entity.Has<Visibility>()) entity.Add<Visibility>(wanted); // at once, or someone new would show for a moment
        float& part = entity.Get<Visibility>().part;
        part += std::clamp(wanted - part, -seconds / fadeSeconds, seconds / fadeSeconds);
        SetVisiblePart(entity, part);
        if (const vox::Entity furniture = FindCarried(scene, player.id); furniture.IsValid() && !IsPushed(furniture)) SetVisiblePart(furniture, part);
    }
}

void AddSightToClient(vox::Scene& scene)
{
    scene.AddSystem("UpdateSight", UpdateSight);
    scene.AddSystem("HideUnseenPlayers", HideUnseenPlayers); // after it, with the rays of this frame
}
