#include "door_leaf.h"
#include "cutaway.h"
#include "shared/building.h"
#include <engine/scene/components.h>

static const float wideOpen = glm::radians(100.0f);

void DoorLeaf::start() {
    const Transform wall = get<Transform>(); // a copy, because the leaf gets a Transform too
    const Block& closed = *typeOf(get<Building>().id).door;
    const float hinge = closed.center.x - closed.size.x / 2; // at its left side
    const glm::vec3 along(glm::cos(wall.angles.y), 0, -glm::sin(wall.angles.y));
    if (get<Door>().open) angle = wideOpen;
    leaf = registry().create();
    registry().emplace<Transform>(leaf, wall.position + along * hinge, wall.angles);
    registry().emplace<Model>(leaf, &mesh);
    registry().emplace<PartOf>(leaf, entity());
}

void DoorLeaf::update(float seconds) {
    const float wanted = get<Door>().open ? wideOpen : 0;
    angle += (wanted - angle) * (1 - glm::exp(-14 * seconds));
    registry().get<Transform>(leaf).angles.y = get<Transform>().angles.y + angle;
}
