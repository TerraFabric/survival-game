#include "blueprint_signs.h"
#include "client/ui/icons.h"
#include "client/ui/style.h"
#include "shared/building.h"
#include "shared/components.h"
#include <engine/scene/components.h>
#include <glm/gtc/constants.hpp>

// Sizes in UI pixels
static const int half = 7;                         // of the sign, from its middle to its sides
static const int above = 16;                       // from the top of the building to the middle of the sign
static const float bobHeight = 5, bobSeconds = 1.4f; // how far it moves up and down, and how long that takes
static const glm::ivec2 sideMargin(36, 16);        // keeps signs at the edge away from the buttons there

// Smaller and smaller squares, so it can point in any direction.
static void drawPointer(Ui& ui, glm::ivec2 middle, glm::vec2 direction, glm::vec4 color) {
    // From the side of the sign, which is a square: further away in the corners.
    float start = float(half) / glm::max(glm::abs(direction.x), glm::abs(direction.y));
    for (int size = 5; size > 0; size -= 2) {
        glm::vec2 place = glm::vec2(middle) + direction * (start + float(5 - size) / 2);
        ui.box(glm::ivec2(glm::round(place)) - size / 2, glm::ivec2(size), color);
    }
}

void drawBlueprintSigns(Ui& ui, const entt::registry& registry, entt::entity player, glm::ivec2 windowSize, float time) {
    const int bob = int(glm::round(bobHeight * (0.5f + 0.5f * glm::sin(time * glm::two_pi<float>() / bobSeconds))));
    const glm::ivec2 screen = Ui::size(windowSize);
    for (auto [cameraEntity, center, camera] : registry.view<const Transform, const Camera>().each())
        for (auto [entity, transform, blueprint] : registry.view<const Transform, const Blueprint>().each()) {
            float height = 0;
            for (const Box& box : typeOf(blueprint.id).shape) height = glm::max(height, box.center.y + box.size.y / 2);
            glm::ivec2 top = Ui::toUi(camera.windowAt(transform.position + glm::vec3(0, height, 0), windowSize, center.position), windowSize);

            glm::ivec2 middle = top - glm::ivec2(0, above);
            if (blueprint.builder == registry.get<Player>(player).number) middle = glm::clamp(middle, sideMargin, screen - sideMargin);
            if (middle == top - glm::ivec2(0, above)) middle.y -= bob; // those at the edge stay still, to point clearly
            glm::vec2 way = top - middle; // straight down, unless the edge stopped it
            glm::vec2 direction = way == glm::vec2(0) ? glm::vec2(0, 1) : glm::normalize(way);

            glm::vec4 color = isComplete(blueprint) ? green : yellow;
            drawPointer(ui, middle, direction, color);
            ui.box(middle - half, glm::ivec2(2 * half), color);
            ui.box(middle - half + 1, glm::ivec2(2 * half - 2), glm::vec4(glm::vec3(backColor), 1));
            drawIcon(ui, Icon::Hammer, middle - iconSize / 2);
        }
}
