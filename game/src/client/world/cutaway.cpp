#include "cutaway.h"
#include "shared/building.h"
#include "shared/components.h"
#include <engine/animation/animator.h>
#include <engine/physics/near.h>
#include <engine/scene/components.h>
#include <set>
#include <vector>

static const float everything = 1000, nothing = -1000;

struct HousePiece {
    entt::entity entity;
    glm::vec3 position;
};

static bool isPartOfHouse(const BuildingType& type) { return type.floor || type.stairs || type.holdsUp || type.overhead; }

static float distanceOnGround(glm::vec3 a, glm::vec3 b) { return glm::length(glm::vec2(a.x - b.x, a.z - b.z)); }

// All that belongs to the house he is in: what is above or below him, what touches that, and so on. Empty when he is outside.
static std::vector<HousePiece> houseAround(const entt::registry& registry, glm::vec3 feet) {
    const float touching = 3.3f; // units between the middles of two pieces
    std::vector<HousePiece> found;
    std::set<entt::entity> known;
    auto add = [&](entt::entity entity, bool isStart, glm::vec3 from) {
        const Building* building = registry.try_get<Building>(entity);
        if (!building || known.contains(entity)) return;
        const BuildingType& type = typeOf(building->id);
        const Transform& transform = registry.get<Transform>(entity);
        if (!isPartOfHouse(type)) return;
        if (isStart ? type.holdsUp || distanceTo(from, transform, type.collider) > 0 // next to a wall is not inside
                    : distanceOnGround(from, transform.position) >= touching) return;
        known.insert(entity);
        found.push_back({entity, transform.position});
    };
    for (entt::entity entity : thingsNear(registry, feet, 0)) add(entity, true, feet);
    for (size_t i = 0; i < found.size(); ++i) { // the list grows while we go through it
        const glm::vec3 from = found[i].position; // a copy, because the list moves when it grows
        for (entt::entity entity : thingsNear(registry, from, touching)) add(entity, false, from);
    }
    return found;
}

// Does this wall stand between him and the camera?
static bool isInFront(const Transform& wall, glm::vec3 feet, glm::vec3 toCamera) {
    const glm::vec3 facing(glm::sin(wall.angles.y), 0, glm::cos(wall.angles.y));
    return glm::dot(wall.position - feet, toCamera) > 0 && glm::abs(glm::dot(facing, toCamera)) > 0.35f; // seen from its side, it hides little
}

void cutAway(entt::registry& registry, entt::entity player) {
    const float above = 1.5f; // units over his feet. What begins higher is on the next storey
    const float cut = 0.5f;   // what is left of a wall
    for (auto [entity, model] : registry.view<Model>().each()) model.visibleTo = everything;
    for (auto [entity, animator] : registry.view<Corpse, Animator>().each()) animator.hidden = false;

    const glm::vec3 feet = registry.get<Transform>(player).position;
    glm::vec3 toCamera(0, 0, 1);
    for (auto [entity, camera] : registry.view<Camera>().each()) toCamera = camera.down();
    const std::vector<HousePiece> house = houseAround(registry, feet);

    for (const HousePiece& piece : house) {
        Model* model = registry.try_get<Model>(piece.entity);
        if (!model) continue;
        const bool isWall = typeOf(registry.get<Building>(piece.entity).id).holdsUp;
        if (piece.position.y > feet.y + above) model->visibleTo = nothing;
        else if (isWall && piece.position.y > feet.y - above && isInFront(registry.get<Transform>(piece.entity), feet, toCamera))
            model->visibleTo = piece.position.y + cut;
    }

    // What lies, stands or walks up there
    auto isUpstairs = [&](glm::vec3 position) {
        if (position.y <= feet.y + above) return false;
        for (const HousePiece& piece : house)
            if (distanceOnGround(piece.position, position) < 2) return true;
        return false;
    };
    if (!house.empty()) {
        for (auto [entity, model, transform] : registry.view<Model, Transform>().each())
            if (isUpstairs(transform.position)) model.visibleTo = nothing;
        for (auto [entity, animator, transform] : registry.view<Animator, Transform>().each())
            if (isUpstairs(transform.position)) animator.hidden = true;
    }
    updateParts(registry);
}

void updateParts(entt::registry& registry) {
    std::vector<entt::entity> left;
    for (auto [entity, part, model] : registry.view<PartOf, Model>().each()) {
        if (registry.valid(part.whole)) model.visibleTo = visibleTo(registry, part.whole);
        else left.push_back(entity);
    }
    registry.destroy(left.begin(), left.end());
}

float visibleTo(const entt::registry& registry, entt::entity thing) {
    const Model* model = registry.try_get<Model>(thing);
    return model ? model->visibleTo : everything;
}
