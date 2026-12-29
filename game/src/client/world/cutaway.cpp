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
    bool operator==(const HousePiece&) const = default;
};

static bool isWall(const BuildingType& type) { return type.holdsUp || !type.fits.empty(); } // or a window in one
static bool isPartOfHouse(const BuildingType& type) { return type.floor || type.stairs || type.overhead || isWall(type); }

static float distanceOnGround(glm::vec3 a, glm::vec3 b) { return glm::length(glm::vec2(a.x - b.x, a.z - b.z)); }

// All that belongs to the house he is in: what is above or below him, what touches that, and so on. Empty when he is outside.
// Looking for it takes long in a large house, so it is kept in the context of the registry until he goes to another piece or something is built.
struct House {
    std::vector<HousePiece> start; // where he stands
    size_t buildings = 0;          // that there were
    std::vector<HousePiece> pieces;
};

static const std::vector<HousePiece>& houseAround(entt::registry& registry, glm::vec3 feet) {
    const float touching = 3.3f; // units between the middles of two pieces
    std::vector<HousePiece> found;
    std::set<entt::entity> known;
    std::set<std::pair<float, float>> places; // where we already looked around. The storeys of a house lie above each other
    auto add = [&](entt::entity entity, bool isStart, glm::vec3 from) {
        const Building* building = registry.try_get<Building>(entity);
        if (!building) return;
        const BuildingType& type = typeOf(building->id);
        const Transform& transform = registry.get<Transform>(entity);
        if (!isPartOfHouse(type)) return;
        if (isStart ? isWall(type) || distanceTo(from, transform, type.collider) > 0 // next to a wall is not inside
                    : distanceOnGround(from, transform.position) >= touching) return;
        if (known.insert(entity).second) found.push_back({entity, transform.position});
    };
    for (entt::entity entity : thingsNear(registry, feet, 0)) add(entity, true, feet);
    House& last = registry.ctx().contains<House>() ? registry.ctx().get<House>() : registry.ctx().emplace<House>();
    const size_t buildings = registry.storage<Building>().size();
    if (last.start == found && last.buildings == buildings) return last.pieces;
    last.start = found;
    last.buildings = buildings;
    for (size_t i = 0; i < found.size(); ++i) { // the list grows while we go through it
        const glm::vec3 from = found[i].position; // a copy, because the list moves when it grows
        if (!places.insert({from.x, from.z}).second) continue;
        for (entt::entity entity : thingsNear(registry, from, touching)) add(entity, false, from);
    }
    last.pieces = std::move(found);
    return last.pieces;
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
    const std::vector<HousePiece>& house = houseAround(registry, feet);

    for (const HousePiece& piece : house) {
        if (!registry.valid(piece.entity) || !registry.all_of<Building>(piece.entity)) continue; // gone since we looked
        Model* model = registry.try_get<Model>(piece.entity);
        if (!model) continue;
        const bool cutsOff = isWall(typeOf(registry.get<Building>(piece.entity).id));
        if (piece.position.y > feet.y + above) model->visibleTo = nothing;
        else if (cutsOff && piece.position.y > feet.y - above && isInFront(registry.get<Transform>(piece.entity), feet, toCamera))
            model->visibleTo = piece.position.y + cut;
    }

    // What lies, stands or walks up there
    glm::vec3 low = feet, high = feet; // the corners of the house, because most of a city is somewhere else
    for (const HousePiece& piece : house) {
        low = glm::min(low, piece.position);
        high = glm::max(high, piece.position);
    }
    auto isUpstairs = [&](glm::vec3 position) {
        if (position.y <= feet.y + above || position.x < low.x - 2 || position.x > high.x + 2 || position.z < low.z - 2 || position.z > high.z + 2) return false;
        for (const HousePiece& piece : house)
            if (distanceOnGround(piece.position, position) < 2) return true;
        return false;
    };
    if (!house.empty()) {
        for (auto [entity, model, transform] : registry.view<Model, Transform>().each())
            if (model.visibleTo != nothing && isUpstairs(transform.position)) model.visibleTo = nothing;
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
