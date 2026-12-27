#include "inventory_screen.h"
#include "items.h"
#include <algorithm>
#include <engine/platform/input.h>
#include <engine/renderer/renderer.h>
#include <engine/scene/components.h>
#include <format>

static const float reach = 1.8f; // units between the player and what counts as nearby
static const int headHeight = 28, padding = 6;

// --- What is on the screen

glm::ivec2 InventoryScreen::panelSize() const { return {200, screen.y - 40}; }

glm::ivec2 InventoryScreen::panelPosition(Side side) const {
    const int gap = 40; // from the middle, so the player stays visible between the panels
    return {side == You ? screen.x / 2 - gap - panelSize().x : screen.x / 2 + gap, 20};
}

static bool isInside(glm::ivec2 point, glm::ivec2 position, glm::ivec2 size) {
    return point.x >= position.x && point.y >= position.y && point.x < position.x + size.x && point.y < position.y + size.y;
}

bool InventoryScreen::isOver(Side side) const { return isInside(mouse, panelPosition(side), panelSize()); }

const InventoryScreen::Row* InventoryScreen::rowUnderMouse() const {
    for (const Row& row : rows)
        if (isInside(mouse, row.position, {panelSize().x, Ui::lineHeight})) return &row;
    return nullptr;
}

// Puts the row below the last one of its side, or leaves it out when it is scrolled away.
void InventoryScreen::addRow(Row row) {
    int line = lines[row.side]++ - scroll[row.side];
    int visible = (panelSize().y - headHeight) / Ui::lineHeight;
    if (line < 0 || line >= visible) return;
    row.position = panelPosition(row.side) + glm::ivec2(0, headHeight + line * Ui::lineHeight);
    rows.push_back(row);
}

static std::string nameOf(const Item& item) {
    return item.count == 1 ? item.type->name : std::format("{} x{}", item.type->name, item.count);
}

void InventoryScreen::addContainer(const entt::registry& registry, Side side, entt::entity entity) {
    const Container& container = registry.get<Container>(entity);
    std::string weight = std::format("{:.1f}", weightInside(registry, entity));
    if (!container.hands) weight += std::format(" / {:.0f} kg", container.maxWeight);
    else weight += " kg";
    entt::entity itself = registry.all_of<Item>(entity) ? entity : entt::entity(entt::null); // a backpack can be dragged, a crate can't
    addRow({side, {}, std::format("{} (up to {})", container.name, sizeNames[int(container.largest)]), weight, entity, itself, true});
    for (entt::entity item : container.items)
        addRow({side, {}, nameOf(registry.get<Item>(item)), std::format("{:.1f}", weightOf(registry, item)), entity, item, false});
    if (container.items.empty()) addRow({side, {}, "empty", "", entity, entt::null, false});
}

void InventoryScreen::makeRows(const entt::registry& registry, entt::entity player) {
    rows.clear();
    lines[You] = lines[Nearby] = 0;
    for (entt::entity container : registry.get<Carrier>(player).containers) addContainer(registry, You, container);

    glm::vec3 here = registry.get<Transform>(player).position;
    auto isNear = [&](const Transform& transform) { return glm::distance(transform.position, here) < reach; };
    for (auto [entity, transform, container] : registry.view<const Transform, const Container>().each())
        if (isNear(transform)) addContainer(registry, Nearby, entity);

    addRow({Nearby, {}, "Ground", "", entt::null, entt::null, true});
    bool empty = true;
    for (auto [entity, transform, item] : registry.view<const Transform, const Item>(entt::exclude<Container>).each())
        if (isNear(transform)) {
            addRow({Nearby, {}, nameOf(item), std::format("{:.1f}", weightOf(registry, entity)), entt::null, entity, false});
            empty = false;
        }
    if (empty) addRow({Nearby, {}, "empty", "", entt::null, entt::null, false});
}

// --- Dragging

// Where would the dragged item go if we let go now, and what stands in the way?
void InventoryScreen::findTarget(const entt::registry& registry, entt::entity player) {
    const Row* row = rowUnderMouse();
    targetContainer = row ? row->container : entt::entity(entt::null);
    problem.clear();
    if (targetContainer != entt::null && targetContainer != dragged) {
        target = Target::Container;
        problem = roomInside(registry, player, dragged, targetContainer).problem;
    } else if (isOver(You)) {
        target = Target::Wear; // next to the lists, or on its own title
        problem = roomToWear(registry, player, dragged).problem;
    } else {
        target = Target::Ground;
    }
}

void InventoryScreen::drop(entt::registry& registry, entt::entity player, float mapSize) {
    if (!problem.empty()) {
        message = problem;
        messageSeconds = 3;
    }
    if (target == Target::Container) {
        putInside(registry, player, dragged, targetContainer);
    } else if (target == Target::Wear) {
        wear(registry, player, dragged);
    } else if (!registry.all_of<Transform>(dragged)) { // not on the ground yet
        // Around the player, each at another angle, so they don't all lie on one spot.
        float angle = float(entt::to_integral(dragged) % 100) * 2.4f;
        glm::vec3 place = registry.get<Transform>(player).position + 0.8f * glm::vec3(glm::sin(angle), 0, glm::cos(angle));
        float edge = mapSize / 2 - 0.5f;
        place = {std::clamp(place.x, -edge, edge), 0, std::clamp(place.z, -edge, edge)};
        putOnGround(registry, dragged, place, angle);
    }
}

void InventoryScreen::update(entt::registry& registry, entt::entity player, const Input& input, float mapSize, float seconds) {
    if (input.wasPressed(Key::Tab)) {
        open = !open;
        dragged = entt::null;
        messageSeconds = 0;
    }
    if (!open) return;

    int scale = Ui::scale(input.windowSize());
    screen = input.windowSize() / scale;
    mouse = glm::ivec2(input.mouse()) / scale;
    messageSeconds -= seconds;

    for (Side side : {You, Nearby}) {
        int visible = (panelSize().y - headHeight) / Ui::lineHeight;
        if (isOver(side)) scroll[side] -= input.wheel();
        scroll[side] = std::clamp(scroll[side], 0, std::max(0, lines[side] - visible));
    }
    makeRows(registry, player);

    if (input.wasPressed(Key::MouseLeft))
        if (const Row* row = rowUnderMouse()) dragged = row->item;
    if (dragged == entt::null) return;

    // The game goes on, so the player can walk away from an item on the ground or in a crate.
    bool carried = false, near = false;
    for (entt::entity container : registry.get<Carrier>(player).containers) {
        const std::vector<entt::entity>& items = registry.get<Container>(container).items;
        carried |= container == dragged || std::find(items.begin(), items.end(), dragged) != items.end();
    }
    glm::vec3 here = registry.get<Transform>(player).position;
    for (auto [entity, transform] : registry.view<Transform>().each()) {
        const Container* container = registry.try_get<Container>(entity);
        bool holdsIt = container && std::find(container->items.begin(), container->items.end(), dragged) != container->items.end();
        near |= (entity == dragged || holdsIt) && glm::distance(transform.position, here) < reach;
    }
    if (!carried && !near) {
        dragged = entt::null;
        return;
    }

    findTarget(registry, player);
    if (!input.isDown(Key::MouseLeft)) {
        drop(registry, player, mapSize);
        dragged = entt::null;
        makeRows(registry, player); // show the change right away
    }
}

// --- Drawing

void InventoryScreen::render(Renderer& renderer, const entt::registry& registry, entt::entity player) const {
    if (!open) return;
    const glm::vec4 back(0.07f, 0.08f, 0.10f, 0.85f), line(0.35f, 0.38f, 0.42f, 1);
    const glm::vec4 bright(0.92f, 0.90f, 0.84f, 1), dim(0.58f, 0.60f, 0.62f, 1);
    const glm::vec4 yellow(0.95f, 0.78f, 0.35f, 1), red(0.95f, 0.45f, 0.38f, 1), marked(1, 1, 1, 0.12f);
    Ui& ui = renderer.ui;
    const int width = panelSize().x;
    auto textRight = [&](glm::ivec2 end, const std::string& text, glm::vec4 color) {
        ui.text({end.x - Ui::textWidth(text), end.y}, text, color);
    };

    for (Side side : {You, Nearby}) {
        glm::ivec2 place = panelPosition(side);
        ui.box(place, panelSize(), back);
        ui.text(place + glm::ivec2(padding, 5), side == You ? "You" : "Nearby", bright);
        ui.box(place + glm::ivec2(padding, headHeight - 4), {width - 2 * padding, 1}, line);
    }

    // The total, and what it does to you.
    const Carrier& carrier = registry.get<Carrier>(player);
    glm::ivec2 you = panelPosition(You);
    bool heavy = burden(registry, player) > 0;
    textRight(you + glm::ivec2(width - padding, 5), std::format("{:.1f} / {:.0f} kg", carriedWeight(registry, player), carrier.comfortable()),
              heavy ? yellow : bright);
    std::string state = heavy ? std::format("Heavy: slower, no running. Most: {:.0f} kg", carrier.most()) : "";
    ui.text(you + glm::ivec2(padding, 15), state, yellow);

    const Row* under = rowUnderMouse();
    for (const Row& row : rows) {
        bool pointed = dragged == entt::null ? &row == under && row.item != entt::null
                                             : row.title && target == Target::Container && row.container == targetContainer;
        if (pointed) ui.box(row.position + glm::ivec2(2, 0), {width - 4, Ui::lineHeight}, marked);
        int indent = row.title ? padding : padding + 8;
        glm::vec4 color = row.item != entt::null && row.item == dragged ? dim : row.title ? yellow : row.item == entt::null ? dim : bright;
        ui.text(row.position + glm::ivec2(indent, 2), row.name, color);
        textRight(row.position + glm::ivec2(width - padding, 2), row.weight, row.title ? bright : dim);
    }

    if (dragged != entt::null) {
        std::string name = nameOf(registry.get<Item>(dragged));
        glm::ivec2 place = mouse + glm::ivec2(8, 4);
        ui.box(place, {std::max(Ui::textWidth(name), Ui::textWidth(problem)) + 7, problem.empty() ? 13 : 24}, back);
        ui.text(place + glm::ivec2(4, 3), name, bright);
        ui.text(place + glm::ivec2(4, 14), problem, red);
    } else if (messageSeconds > 0) {
        int length = Ui::textWidth(message);
        glm::ivec2 place(screen.x / 2 - length / 2, screen.y - 15);
        ui.box(place - glm::ivec2(4, 3), {length + 7, 13}, back);
        ui.text(place, message, red);
    }
}
