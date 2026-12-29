#include "grass_field.h"
#include "grass.h"
#include "shared/building.h"
#include "shared/ground.h"
#include <algorithm>
#include <engine/scene/components.h>

static const int patchSize = 16; // units

using Place = std::pair<int, int>;
static Place placeAt(glm::vec2 position) { return {int(glm::floor(position.x / patchSize)), int(glm::floor(position.y / patchSize))}; }
static glm::vec2 cornerOf(Place place) { return glm::vec2(place.first, place.second) * float(patchSize); }

void GrassField::grow(const entt::registry& registry, const Camera& camera, glm::vec3 target, glm::ivec2 windowSize) {
    // What the screen shows of the ground, and a bit more, for grass that is as high as the edge of the screen.
    const float more = 2; // units
    const glm::vec3 middle = target - camera.back() * (target.y / camera.back().y); // on the ground, also when we look at an upper floor
    glm::vec2 low(middle.x, middle.z), high = low;
    for (int x : {0, windowSize.x})
        for (int y : {0, windowSize.y}) {
            const glm::vec3 corner = camera.groundAt({x, y}, windowSize, middle);
            low = glm::min(low, glm::vec2(corner.x, corner.z) - more);
            high = glm::max(high, glm::vec2(corner.x, corner.z) + more);
        }
    const Place first = placeAt(low), last = placeAt(high);
    std::erase_if(patches, [&](const auto& pair) { // one further is kept, for when we go back
        return pair.first.first < first.first - 1 || pair.first.first > last.first + 1 || pair.first.second < first.second - 1 || pair.first.second > last.second + 1;
    });

    std::map<Place, std::vector<glm::vec4>> floors;
    for (auto [entity, transform, building] : registry.view<const Transform, const Building>().each()) {
        const float far = patchSize * 2.0f; // units. A patch and the size of a floor
        const glm::vec3& at = transform.position;
        if (at.y > 0.5f || at.x < low.x - far || at.x > high.x + far || at.z < low.y - far || at.z > high.y + far) continue;
        const BuildingType& type = typeOf(building.id);
        if (!type.floor) continue;
        const float half = glm::max(type.collider.halfSize.x, type.collider.halfSize.y); // floors are squares
        const glm::vec2 from = glm::vec2(transform.position.x, transform.position.z) - half, to = from + 2 * half;
        const Place start = placeAt(from), end = placeAt(to);
        for (int z = start.second; z <= end.second; ++z)
            for (int x = start.first; x <= end.first; ++x) floors[{x, z}].push_back({from, to});
    }
    for (auto& [place, list] : floors) std::sort(list.begin(), list.end(), [](glm::vec4 a, glm::vec4 b) { return a.x != b.x ? a.x < b.x : a.y < b.y; });

    std::vector<Place> wrong; // missing, or from before something changed
    for (int z = first.second; z <= last.second; ++z)
        for (int x = first.first; x <= last.first; ++x)
            if (const auto patch = patches.find({x, z}); patch == patches.end() || patch->second.covered != floors[{x, z}]
                || patch->second.tiles != tilesAround(registry, patchSize * glm::ivec2(x, z), patchSize)
                || patch->second.lines != linesAround(registry, patchSize * glm::ivec2(x, z), patchSize)) wrong.push_back({x, z});
    if (wrong.empty()) return;
    const Place here = placeAt({middle.x, middle.z});
    if (patches.contains(here)) { // only the closest
        auto far = [&](Place place) { return glm::distance(cornerOf(place) + patchSize / 2.0f, glm::vec2(middle.x, middle.z)); };
        wrong = {*std::min_element(wrong.begin(), wrong.end(), [&](Place a, Place b) { return far(a) < far(b); })};
    }
    for (Place place : wrong) {
        const glm::vec2 corner = cornerOf(place);
        Patch& patch = patches[place];
        patch.tiles = tilesAround(registry, glm::ivec2(corner), patchSize);
        patch.lines = linesAround(registry, glm::ivec2(corner), patchSize);
        GroundPiece ground = makePiece(patch.tiles, patch.lines, glm::ivec2(corner), patchSize);
        patch.covered = floors[place];
        const std::vector<Vertex> blades = makeGrass(ground, corner, patchSize, patch.covered);
        darkenBelowGrass(ground, corner, patchSize); // after the grass, which takes its colors from it
        patch.ground = std::make_unique<Texture>(ground.image);
        patch.grass = blades.empty() ? nullptr : std::make_unique<Mesh>(blades);
    }
}

void GrassField::render(Renderer& renderer) const {
    for (const auto& [place, patch] : patches) {
        const glm::vec3 corner(cornerOf(place).x, 0, cornerOf(place).y);
        renderer.drawGround(*patch.ground, corner, patchSize);
        // No edge lines. Thousands of tiny shadows would only be noise. The feet in it are no silhouette.
        if (patch.grass) renderer.drawMesh(*patch.grass, corner, {}, false, false, false, true);
    }
}
