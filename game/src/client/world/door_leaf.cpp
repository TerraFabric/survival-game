#include "door_leaf.h"
#include "cutaway.h"
#include "shared/building.h"
#include <engine/scene/components.h>

static const float wideOpen = glm::radians(100.0f);

void DoorLeaf::start() {
    if (isOpen(registry(), entity())) angle = wideOpen;
    leaf = registry().create();
    registry().emplace<Transform>(leaf);
    registry().emplace<Model>(leaf, &mesh);
    registry().emplace<PartOf>(leaf, entity());
}

void DoorLeaf::update(float seconds) {
    const float wanted = isOpen(registry(), entity()) ? wideOpen : 0;
    angle += (wanted - angle) * (1 - glm::exp(-14 * seconds));
    const Transform& wall = get<Transform>(); // it can move in the map editor
    const BuildingType& type = typeOf(get<Building>().id);
    const Block& closed = type.door ? *type.door : *type.glass;
    const float hinge = closed.center.x - closed.size.x / 2; // at its left side
    const glm::vec3 along(glm::cos(wall.angles.y), 0, -glm::sin(wall.angles.y));
    registry().get<Transform>(leaf) = {wall.position + along * hinge, {0, wall.angles.y + angle, 0}};
}
