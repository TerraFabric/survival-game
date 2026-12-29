#include "map_screen.h"
#include "map_buildings.h"
#include "client/settings/settings.h"
#include "client/ui/work_details.h"
#include "shared/components.h"
#include "shared/player.h"
#include <algorithm>
#include <engine/platform/input.h>
#include <engine/renderer/camera.h>
#include <engine/scene/components.h>

// Sizes in UI pixels
static const glm::ivec2 largest(780, 460), roomAround(110, 60); // of the window, and between it and the edges of the screen
static const int footHeight = 22;
static const int zoomSteps = 4; // each step shows twice as much to the side

void MapScreen::toggle() {
    panel.open = !panel.open;
    follows = true;
    dragging = false;
}

Rect MapScreen::area() const {
    return {panel.position + glm::ivec2(Panel::side, Panel::titleHeight), panel.size - glm::ivec2(2 * Panel::side, Panel::titleHeight + footHeight + Panel::bottom)};
}
Rect MapScreen::findButton() const { return {panel.position + panel.size - glm::ivec2(Panel::side + 60, Panel::bottom + 18), {60, 18}}; }

DioramaView MapScreen::view() const {
    DioramaView view;
    view.target = middle;
    view.yaw = yaw;
    view.unitsPerPixel = 0.4f * float(1 << zoom);
    view.size = area().size;
    return view;
}

void MapScreen::update(const entt::registry& registry, entt::entity player, const Input& input, bool covered) {
    if (input.wasPressed(keyOf(Action::Map))) toggle();
    panel.update(input, glm::min(largest, Ui::size(input.windowSize()) - roomAround), covered);
    if (!panel.open) return;

    for (auto [entity, camera] : registry.view<const Camera>().each()) yaw = camera.yaw;
    const glm::vec2 mouse = panel.mouse - area().position;
    const bool clicked = input.wasPressed(Key::MouseLeft);
    if (panel.isOver(area())) {
        const glm::vec3 before = view().groundAt(mouse);
        zoom = std::clamp(zoom - input.wheel(), 0, zoomSteps - 1);
        if (!follows) middle += before - view().groundAt(mouse); // what is under the mouse stays there
        if (clicked) {
            dragging = true;
            grabbed = view().groundAt(mouse);
        }
    }
    if (clicked && panel.isOver(findButton())) follows = true;
    dragging &= input.isDown(Key::MouseLeft);
    if (dragging) {
        const glm::vec3 way = grabbed - view().groundAt(mouse);
        if (glm::length(way) > 0.01f) follows = false; // a click alone moves nothing
        middle += way;
    }
    if (follows) middle = registry.get<Transform>(player).position;
    middle = glm::clamp(glm::vec3(middle.x, 0, middle.z), -mapSize / 2, mapSize / 2);
    shown = &picture.draw(view());
}

// What the colors mean, in the lower left corner of the map.
void MapScreen::drawLegend(Ui& ui) const {
    const int line = 13, edge = 5, count = int(mapBuildings().size());
    int width = 0;
    for (const MapBuilding& kind : mapBuildings()) width = std::max(width, Ui::textWidth(kind.name));
    const glm::ivec2 size(width + 2 * edge + 14, count * line + 2 * edge - 3);
    const glm::ivec2 corner(area().position.x + 6, area().position.y + area().size.y - size.y - 6);
    ui.box(corner - 1, size + 2, softInk);
    ui.box(corner, size, paperColor);
    for (int i = 0; i < count; ++i) {
        const glm::ivec2 place = corner + edge + glm::ivec2(0, i * line);
        ui.box(place, {9, 9}, glm::vec4(mapBuildings()[i].color, 1));
        ui.text(place + glm::ivec2(14, 1), mapBuildings()[i].name, ink);
    }
}

// A dot with a line to where he looks.
void MapScreen::drawPerson(Ui& ui, const Transform& transform, glm::vec4 color, const std::string& name) const {
    const DioramaView from = view();
    const glm::vec3 feet(transform.position.x, 0, transform.position.z);
    const glm::vec2 pixel = from.pixelOf(feet);
    const glm::ivec2 dot = area().position + glm::ivec2(glm::floor(pixel));
    const int room = 10; // so it stays inside of the map
    if (!Rect{area().position + room, area().size - 2 * room}.has(dot)) return;
    const glm::vec3 ahead(glm::sin(transform.angles.y), 0, glm::cos(transform.angles.y));
    const glm::vec2 way = glm::normalize(from.pixelOf(feet + ahead) - pixel);
    for (int i = 3; i <= 8; ++i) ui.box(dot + glm::ivec2(glm::round(way * float(i))) - 1, {2, 2}, color);
    ui.box(dot - 3, {6, 6}, ink);
    ui.box(dot - 2, {4, 4}, color);
    if (name.empty()) return;
    const int width = Ui::textWidth(name), left = area().position.x + 2, right = area().position.x + area().size.x - width - 2;
    ui.text({std::clamp(dot.x - width / 2, left, std::max(left, right)), dot.y + 10 > area().position.y + area().size.y - 9 ? dot.y - 18 : dot.y + 10}, name, ink);
}

void MapScreen::render(Ui& ui, const entt::registry& registry, entt::entity player) const {
    if (!panel.open || !shown) return;
    panel.draw(ui, "Map");
    const Rect map = area();
    ui.picture(map.position, *shown);
    ui.box(map.position - 1, {map.size.x + 2, 1}, softInk);
    ui.box(map.position + glm::ivec2(-1, map.size.y), {map.size.x + 2, 1}, softInk);
    ui.box(map.position + glm::ivec2(-1, 0), {1, map.size.y}, softInk);
    ui.box(map.position + glm::ivec2(map.size.x, 0), {1, map.size.y}, softInk);

    for (auto [entity, transform, someone] : registry.view<const Transform, const Player>().each())
        if (entity != player && !someone.dead) drawPerson(ui, transform, greenInk, someone.name);
    drawPerson(ui, registry.get<Transform>(player), redInk, ""); // last, so he is in front

    drawLegend(ui);

    ui.text({map.position.x + 3, findButton().position.y + 6}, "Drag to look around, wheel to zoom", softInk);
    if (!follows) drawButton(ui, panel, findButton(), "Find me", true);
}
