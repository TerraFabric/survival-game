#include "map_screen.h"
#include "client/settings/settings.h"
#include "client/ui/work_details.h"
#include "shared/components.h"
#include "shared/player.h"
#include <algorithm>
#include <engine/platform/input.h>
#include <engine/scene/components.h>

// Sizes in UI pixels
static const glm::ivec2 largest(780, 460), roomAround(110, 60); // of the window, and between it and the edges of the screen
static const int footHeight = 22;
static const int boxSize = 100; // of the lines on the paper

void MapScreen::toggle() {
    panel.open = !panel.open;
    follows = true;
    dragging = false;
}

Rect MapScreen::area() const {
    return {panel.position + glm::ivec2(Panel::side, Panel::titleHeight), panel.size - glm::ivec2(2 * Panel::side, Panel::titleHeight + footHeight + Panel::bottom)};
}
Rect MapScreen::findButton() const { return {panel.position + panel.size - glm::ivec2(Panel::side + 60, Panel::bottom + 18), {60, 18}}; }
glm::ivec2 MapScreen::corner() const { return glm::ivec2(glm::round(middle / MapPicture::unitsPerPixel(zoom))) - area().size / 2; }

void MapScreen::update(const entt::registry& registry, entt::entity player, const Input& input, bool covered) {
    if (input.wasPressed(keyOf(Action::Map))) toggle();
    panel.update(input, glm::min(largest, Ui::size(input.windowSize()) - roomAround), covered);
    if (!panel.open) return;

    const glm::vec2 fromMiddle = panel.mouse - area().position - area().size / 2; // the mouse
    const bool clicked = input.wasPressed(Key::MouseLeft);
    if (panel.isOver(area())) {
        const int before = zoom;
        zoom = std::clamp(zoom - input.wheel(), 0, MapPicture::zoomSteps - 1);
        if (!follows) middle += fromMiddle * (MapPicture::unitsPerPixel(before) - MapPicture::unitsPerPixel(zoom)); // what is under the mouse stays there
        if (clicked) {
            dragging = true;
            grabbed = middle + fromMiddle * MapPicture::unitsPerPixel(zoom);
        }
    }
    if (clicked && panel.isOver(findButton())) follows = true;
    dragging &= input.isDown(Key::MouseLeft);
    if (dragging) {
        const glm::vec2 wanted = grabbed - fromMiddle * MapPicture::unitsPerPixel(zoom);
        if (glm::distance(wanted, middle) > 0.01f) follows = false; // a click alone moves nothing
        middle = wanted;
    }
    if (follows) {
        const glm::vec3 feet = registry.get<Transform>(player).position;
        middle = {feet.x, feet.z};
    }
    middle = glm::clamp(middle, -mapSize / 2, mapSize / 2);

    const glm::ivec2 size = area().size;
    const float units = MapPicture::unitsPerPixel(zoom);
    const bool isNew = picture.load(glm::vec2(corner()) * units, glm::vec2(corner() + size) * units);
    if (!isNew && shown && shownCorner == corner() && shownZoom == zoom && shown->width == size.x && shown->height == size.y) return;
    shown = std::make_unique<Texture>(picture.cut(corner(), size, zoom));
    shownCorner = corner();
    shownZoom = zoom;
}

// A dot with a line to where he looks.
void MapScreen::drawPerson(Ui& ui, const Transform& transform, glm::vec4 color, const std::string& name) const {
    const glm::vec2 place(transform.position.x, transform.position.z);
    const glm::ivec2 dot = area().position + glm::ivec2(glm::floor(place / MapPicture::unitsPerPixel(zoom))) - corner();
    const int room = 10; // so it stays inside of the map
    if (!Rect{area().position + room, area().size - 2 * room}.has(dot)) return;
    const glm::vec2 way(glm::sin(transform.angles.y), glm::cos(transform.angles.y));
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

    // The lines of the paper go through the middle of the world, so they move with the map.
    const glm::ivec2 first = ((-corner() % boxSize) + boxSize) % boxSize;
    for (int x = first.x; x < map.size.x; x += boxSize) ui.box(map.position + glm::ivec2(x, 0), {1, map.size.y}, ruleColor);
    for (int y = first.y; y < map.size.y; y += boxSize) ui.box(map.position + glm::ivec2(0, y), {map.size.x, 1}, ruleColor);
    ui.box(map.position - 1, {map.size.x + 2, 1}, softInk);
    ui.box(map.position + glm::ivec2(-1, map.size.y), {map.size.x + 2, 1}, softInk);
    ui.box(map.position + glm::ivec2(-1, 0), {1, map.size.y}, softInk);
    ui.box(map.position + glm::ivec2(map.size.x, 0), {1, map.size.y}, softInk);

    for (auto [entity, transform, someone] : registry.view<const Transform, const Player>().each())
        if (entity != player && !someone.dead) drawPerson(ui, transform, greenInk, someone.name);
    drawPerson(ui, registry.get<Transform>(player), redInk, ""); // last, so he is in front

    const int metres = int(boxSize * MapPicture::unitsPerPixel(zoom));
    ui.text({map.position.x + 3, findButton().position.y + 6}, "A box is " + std::to_string(metres) + " m wide. Drag to look around, wheel to zoom", softInk);
    if (!follows) drawButton(ui, panel, findButton(), "Find me", true);
}
