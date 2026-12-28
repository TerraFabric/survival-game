#include "grass_field.h"
#include "grass.h"
#include "shared/building.h"
#include "shared/components.h"
#include "shared/grass.h"
#include <algorithm>
#include <engine/scene/components.h>

GrassField::GrassField() : ground(paintGround(groundImage(), mapSize)) {}

void GrassField::grow(entt::registry& registry) {
    std::vector<glm::vec4> now;
    for (auto [entity, transform, building] : registry.view<const Transform, const Building>().each()) {
        const BuildingType& type = typeOf(building.id);
        if (!type.floor || transform.position.y > 0.5f) continue;
        const float half = glm::max(type.collider.halfSize.x, type.collider.halfSize.y); // floors are squares
        now.push_back({transform.position.x - half, transform.position.z - half, transform.position.x + half, transform.position.z + half});
    }
    std::sort(now.begin(), now.end(), [](glm::vec4 a, glm::vec4 b) { return a.x != b.x ? a.x < b.x : a.y < b.y; });
    if (grass && now == covered) return;
    covered = now;
    grass = std::make_unique<Mesh>(makeGrass(groundImage(), mapSize, covered));
    if (field == entt::null) {
        field = registry.create();
        registry.emplace<Transform>(field);
    }
    // No edge lines. Thousands of tiny shadows would only be noise. The feet in it are no silhouette.
    Model blades{grass.get(), false, false, false};
    blades.facesCamera = true;
    registry.emplace_or_replace<Model>(field, blades);
}

void GrassField::render(Renderer& renderer) const { renderer.drawGround(ground, mapSize); }
