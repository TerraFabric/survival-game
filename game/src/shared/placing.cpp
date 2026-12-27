#include "placing.h"
#include "building.h"
#include "components.h"
#include <engine/scene/components.h>

// Is this place straight above, below or inside a box of a building?
static bool isOverBox(glm::vec3 position, const Transform& building, const Box& box) {
    Transform middle = building; // of the box. Turned with the building
    float c = glm::cos(building.angles.y), s = glm::sin(building.angles.y);
    middle.position += glm::vec3(c * box.center.x + s * box.center.z, 0, -s * box.center.x + c * box.center.z);
    return distanceTo(position, middle, Collider{.halfSize = {box.size.x / 2, box.size.z / 2}}) == 0;
}

float surfaceUnder(const entt::registry& registry, glm::vec3 position) {
    float highest = 0;
    for (auto [entity, transform, building] : registry.view<const Transform, const Building>().each())
        for (const Box& box : typeOf(building.id).shape) {
            float top = transform.position.y + box.center.y + box.size.y / 2;
            if (top > highest && top < position.y + 0.05f && isOverBox(position, transform, box)) highest = top; // a bit extra, for rounding
        }
    return highest;
}

std::string placeItemProblem(const entt::registry& registry, entt::entity player, glm::vec3 position) {
    glm::vec3 from = registry.get<Transform>(player).position;
    if (glm::distance(glm::vec2(from.x, from.z), glm::vec2(position.x, position.z)) >= reach) return "Too far away";
    if (glm::max(glm::abs(position.x), glm::abs(position.z)) > mapSize / 2 - 0.5f) return "Outside of the map";

    float height = position.y + 0.02f;
    for (auto [entity, transform, building] : registry.view<const Transform, const Building>().each())
        for (const Box& box : typeOf(building.id).shape)
            if (glm::abs(height - transform.position.y - box.center.y) < box.size.y / 2 && isOverBox(position, transform, box))
                return "Something is in the way";
    // Trees and the windmill: we don't know their exact shape here.
    for (auto [entity, transform, collider] : registry.view<const Transform, const Collider>(entt::exclude<Building>).each())
        if (collider.solid && !collider.moves && distanceTo(position, transform, collider) == 0) return "Something is in the way";
    return "";
}

void placeItem(entt::registry& registry, entt::entity item, int count, glm::vec3 position, float angle) {
    if (count > 0 && count < registry.get<Item>(item).count) { // the rest stays where it is
        ItemId id = registry.get<Item>(item).id;
        removeSome(registry, item, count);
        item = addItem(registry, id, count);
    }
    putOnGround(registry, item, position, angle);
}

void letItemsFall(entt::registry& registry) {
    for (auto [entity, item, transform] : registry.view<const Item, Transform>().each())
        transform.position.y = surfaceUnder(registry, transform.position);
}
