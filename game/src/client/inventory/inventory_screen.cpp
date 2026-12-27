#include "inventory_screen.h"
#include "client/crafting/recipe_text.h"
#include "shared/knowledge.h"
#include <algorithm>
#include <engine/platform/input.h>
#include <engine/scene/components.h>
#include <format>

// Sizes in UI pixels
static const int listWidth = 206, columnWidth = 20;
static const int titleHeight = 13, headHeight = 11, rowHeight = 12, visibleRows = 10, footHeight = 13;
static const glm::ivec2 windowSize(listWidth + columnWidth, titleHeight + headHeight + visibleRows * rowHeight + footHeight);

// Where the columns of a list start or end
static const int nameX = 17, countEnd = 108, categoryX = 118, weightEnd = listWidth - 6;

template <typename List>
static bool contains(const List& list, entt::entity entity) {
    return std::find(list.begin(), list.end(), entity) != list.end();
}

// --- Where the parts are

Rect InventoryScreen::whole(Side side) const { return {windows[side].position, windowSize}; }
Rect InventoryScreen::titleBar(Side side) const { return {windows[side].position, {windowSize.x, titleHeight}}; }
Rect InventoryScreen::closeButton(Side side) const {
    return {windows[side].position + glm::ivec2(windowSize.x - titleHeight, 0), glm::ivec2(titleHeight)};
}
Rect InventoryScreen::iconColumn(Side side) const { // at the outer side of each window
    int x = side == Carried ? 0 : listWidth;
    return {windows[side].position + glm::ivec2(x, titleHeight), {columnWidth, windowSize.y - titleHeight}};
}
Rect InventoryScreen::icon(Side side, int number) const {
    return {iconColumn(side).position + glm::ivec2(1, 1 + number * 18), glm::ivec2(18)};
}
Rect InventoryScreen::row(Side side, int line) const {
    int x = side == Carried ? columnWidth : 0;
    return {windows[side].position + glm::ivec2(x, titleHeight + headHeight + line * rowHeight), {listWidth, rowHeight}};
}

// --- What is under the mouse

bool InventoryScreen::isOver(Side side) const {
    if (covered || (side == Carried && isOver(Nearby))) return false; // that one is in front
    return windows[side].open && whole(side).has(mouse);
}

int InventoryScreen::iconUnderMouse(Side side) const {
    if (!isOver(side)) return -1;
    for (int i = 0; i < int(windows[side].containers.size()); ++i)
        if (icon(side, i).has(mouse)) return i;
    return -1;
}

entt::entity InventoryScreen::itemUnderMouse(const entt::registry& registry) const {
    for (Side side : {Carried, Nearby}) {
        if (!isOver(side)) continue;
        const Window& window = windows[side];
        for (int line = 0; line < visibleRows && line + window.scroll < int(window.items.size()); ++line)
            if (row(side, line).has(mouse)) return window.items[line + window.scroll];
        int number = iconUnderMouse(side); // a backpack is an item too, but the hands and a crate are not
        if (number >= 0 && window.containers[number] != entt::null && registry.all_of<Item>(window.containers[number]))
            return window.containers[number];
    }
    return entt::null;
}

// --- Looking up what there is

std::vector<entt::entity> InventoryScreen::itemsIn(const entt::registry& registry, entt::entity player, entt::entity container) const {
    if (container != entt::null) return registry.get<Container>(container).items;
    std::vector<entt::entity> items; // on the ground
    for (auto [entity, transform, item] : registry.view<const Transform, const Item>().each())
        if (isInReach(registry, player, entity)) items.push_back(entity);
    return items;
}

void InventoryScreen::lookUp(const entt::registry& registry, entt::entity player) {
    windows[Carried].containers = registry.get<Carrier>(player).containers;
    windows[Nearby].containers = {entt::null};
    for (auto [entity, transform, container] : registry.view<const Transform, const Container>().each())
        if (isInReach(registry, player, entity)) windows[Nearby].containers.push_back(entity);

    for (Window& window : windows) {
        if (!contains(window.containers, window.selected)) { // the first time, or it is no longer here
            window.selected = window.containers.front();
            window.scroll = 0;
        }
        window.items = itemsIn(registry, player, window.selected);
        window.scroll = std::clamp(window.scroll, 0, std::max(0, int(window.items.size()) - visibleRows));
    }
    // The player can walk away from things, and a stack can disappear into another one.
    // The menu can also be about an item in the world that is far away, because he walks there by himself.
    if (dragged != entt::null && (!registry.valid(dragged) || !canReach(registry, player, dragged))) dragged = entt::null;
    if (menuItem != entt::null && (!registry.valid(menuItem) || (!registry.all_of<Transform>(menuItem) && !canReach(registry, player, menuItem))))
        menuItem = entt::null;
}

// What he knows how to make with the item of the menu, as a material or as a tool.
void InventoryScreen::addRecipes(const entt::registry& registry, entt::entity player, bool isFar) {
    const ItemType& type = registry.get<Item>(menuItem).type();
    const ItemId id = registry.get<Item>(menuItem).id;
    const std::vector<entt::entity> usable = usableItems(registry, player);
    for (int i = 0; i < int(allRecipes().size()); ++i) {
        const Recipe& recipe = allRecipes()[i];
        auto isIt = [&](const Work::Part& part) { return part.item == id; };
        auto isUse = [&](const std::string& use) { return std::find(type.uses.begin(), type.uses.end(), use) != type.uses.end(); };
        bool usesIt = std::any_of(recipe.materials.begin(), recipe.materials.end(), isIt) || std::any_of(recipe.tools.begin(), recipe.tools.end(), isUse);
        if (!usesIt || !knows(registry, player, recipe)) continue;
        std::string problem = recipeProblem(registry, player, usable, recipe, isFar);
        options.push_back({"Make " + recipe.name, ItemAction::Put, entt::null, {problem.empty() ? 1 : 0, problem}, 0, "Make", recipe.name, recipeTip(recipe), i});
        const int times = timesPossible(registry, usable, recipe);
        if (problem.empty() && (isFar || times > 1)) {
            Option all = options.back();
            all.inGroup = isFar ? "All" : allText(times);
            all.repeat = 1;
            options.push_back(all);
        }
    }
}

// Everything that can be done with the item of the menu.
void InventoryScreen::makeOptions(const entt::registry& registry, entt::entity player) {
    options.clear();
    menu.lines.clear();
    if (menuItem == entt::null) return;
    if (registry.all_of<Wearable>(menuItem) && !contains(windows[Carried].containers, menuItem))
        options.push_back({"Wear", ItemAction::Wear, entt::null, roomToWear(registry, player, menuItem)});
    const bool isFar = !canReach(registry, player, menuItem);
    for (const Window& window : windows)
        for (entt::entity entity : window.containers) {
            if (entity == entt::null || entity == menuItem) continue;
            if (isFar && &window == &windows[Nearby]) continue; // what is close now, won't be when he is there
            const Container& container = registry.get<Container>(entity);
            if (contains(container.items, menuItem)) continue;
            Room room = roomInside(registry, player, menuItem, entity);
            std::string only = room.count > 0 && !room.problem.empty() ? std::format(" (only {})", room.count) : "";
            if (!container.hands) {
                options.push_back({"Put in " + container.name + only, ItemAction::Put, entity, room, 0, "Put in", container.name + only});
                continue;
            }
            const std::string take = "Take in hands";
            options.push_back({take + only, ItemAction::Put, entity, room, 0, take, "All" + only});
            if (registry.get<Item>(menuItem).count > 1)
                options.push_back({take, ItemAction::Put, entity, room.count > 0 ? Room{1} : room, 1, take, "One"});
        }
    ItemId id = registry.get<Item>(menuItem).id;
    if (!typeOf(id).teaches.empty())
        options.push_back({"Read", ItemAction::Read, entt::null,
                           teachesSomethingNew(registry, player, id) ? Room{1} : Room{0, "There is nothing new for you in it"}});
    addRecipes(registry, player, isFar);
    int count = registry.get<Item>(menuItem).count;
    options.push_back({"Place", ItemAction::Place, entt::null, {1}, 0, "Place", "All"});
    if (count > 1) options.push_back({"Place", ItemAction::Place, entt::null, {1}, 1, "Place", "One by one"});
    if (!registry.all_of<Transform>(menuItem)) options.push_back({"Drop", ItemAction::Drop, entt::null, {1}});
    for (int i = 0; i < int(options.size()); ++i) {
        const Option& option = options[i];
        if (option.repeat) continue; // is in the menu of the one before it
        Menu::Line line{option.label, i, option.room.count > 0, option.tip};
        if (!option.room.problem.empty()) line.tip.push_back(option.room.problem);
        if (i + 1 < int(options.size()) && options[i + 1].repeat) line.more = {{"One", i}, {options[i + 1].inGroup, i + 1}};
        auto isSame = [&](const Option& other) { return !option.group.empty() && other.group == option.group && !other.repeat; };
        if (std::count_if(options.begin(), options.end(), isSame) < 2) {
            menu.lines.push_back(line);
            continue;
        }
        auto first = std::find_if(menu.lines.begin(), menu.lines.end(), [&](const Menu::Line& other) { return other.label == option.group; });
        if (first == menu.lines.end()) first = menu.lines.insert(first, {option.group, 0, false});
        line.label = option.inGroup;
        first->possible |= line.possible;
        first->more.push_back(line);
    }
    menu.update(mouse, screen);
}

// --- Doing things

void InventoryScreen::act(const Option& option, entt::entity item) {
    if (!option.room.problem.empty()) say(option.room.problem);
    if (option.recipe >= 0) { // the item is where he walks to first, if it lies far away
        if (option.room.count > 0) task = Task{Task::Craft, option.recipe, item, option.repeat};
        return;
    }
    wanted = ItemAction{option.action, item, option.container, option.count};
}

// What would happen if we let go of the dragged item here?
void InventoryScreen::findTarget(const entt::registry& registry, entt::entity player) {
    hasTarget = !covered;
    if (covered) return;
    for (Side side : {Carried, Nearby}) {
        if (!isOver(side)) continue;
        int number = iconUnderMouse(side);
        if (side == Carried && number < 0 && iconColumn(side).has(mouse)) { // next to the icons of what he wears
            target = {"", ItemAction::Wear, entt::null, roomToWear(registry, player, dragged)};
            return;
        }
        entt::entity container = number >= 0 ? windows[side].containers[number] : windows[side].selected;
        if (container == dragged || titleBar(side).has(mouse)) hasTarget = false;
        else if (container == entt::null) target = {"", ItemAction::Drop, entt::null, {1}};
        else target = {"", ItemAction::Put, container, roomInside(registry, player, dragged, container)};
        return;
    }
    target = {"", ItemAction::Place, entt::null, {1}}; // in the world, outside of the windows
}

void InventoryScreen::click(const entt::registry& registry) {
    if (menuItem != entt::null) { // a click closes the menu, except on a line that only opens more
        int picked = menu.pick();
        if (picked == Menu::opensMore) return;
        if (picked != Menu::nothing) act(options[picked], menuItem);
        menuItem = entt::null;
        return;
    }
    for (Side side : {Carried, Nearby}) {
        if (!isOver(side)) continue;
        if (closeButton(side).has(mouse)) {
            windows[side].open = false;
            return;
        }
        if (titleBar(side).has(mouse)) {
            moving = side;
            grabbed = mouse - windows[side].position;
            return;
        }
        if (int number = iconUnderMouse(side); number >= 0) {
            windows[side].selected = windows[side].containers[number];
            windows[side].scroll = 0;
        }
    }
    dragged = itemUnderMouse(registry);
    dragStart = mouse;
    dragMoved = false;
}

void InventoryScreen::toggle() {
    bool open = !isOpen();
    for (Window& window : windows) window.open = open;
    dragged = menuItem = entt::null;
}

void InventoryScreen::showMenu(const entt::registry& registry, entt::entity player, entt::entity item) {
    lookUp(registry, player); // where it can go. Without the windows, nobody has looked yet
    menuItem = item;
    menu.open(mouse);
    makeOptions(registry, player); // the menu is drawn before the next update
}

void InventoryScreen::show(const entt::registry& registry, entt::entity player, entt::entity container) {
    if (!isOpen()) toggle();
    windows[Nearby].open = true;
    windows[Nearby].selected = container;
    windows[Nearby].scroll = 0;
    lookUp(registry, player); // the windows are drawn before the next update
}

void InventoryScreen::say(const std::string& text, glm::vec4 color) {
    message = text;
    messageColor = color;
    messageSeconds = glm::max(3.0f, 0.07f * float(text.size())); // longer ones take longer to read
}

std::optional<ItemAction> InventoryScreen::update(const entt::registry& registry, entt::entity player, const Input& input, float seconds, bool covered) {
    this->covered = covered;
    wanted.reset();
    task.reset();
    inWorld = false;
    if (input.wasPressed(Key::Tab)) toggle();
    screen = Ui::size(input.windowSize());
    mouse = Ui::toUi(input.mouse(), input.windowSize());
    messageSeconds -= seconds;

    // Worked out again every frame, so nothing special has to happen after a resize.
    const glm::ivec2 top(screen.x / 2, 0);
    if (!input.isDown(Key::MouseLeft)) moving = -1;
    for (Window& window : windows) window.position = glm::max(glm::min(top + window.offset, screen - windowSize), glm::ivec2(0));
    if (moving >= 0) {
        Window& window = windows[moving];
        window.position = glm::max(glm::min(mouse - grabbed, screen - windowSize), glm::ivec2(0));
        window.offset = window.position - top;
    }
    if (!isOpen() && menuItem == entt::null) {
        mouseTaken = false;
        dragged = menuItem = entt::null;
        moving = -1;
        return wanted;
    }

    lookUp(registry, player);
    makeOptions(registry, player);
    for (Side side : {Carried, Nearby})
        if (isOver(side)) windows[side].scroll -= input.wheel(); // lookUp() keeps it in range

    // Before the click, because that can close what is under the mouse.
    mouseTaken = isOver(Carried) || isOver(Nearby) || menuItem != entt::null || dragged != entt::null || moving >= 0;
    if (input.wasPressed(Key::MouseLeft) && !covered) click(registry);
    if (input.wasPressed(Key::MouseRight) && !covered && dragged == entt::null) {
        menuItem = itemUnderMouse(registry);
        menu.open(mouse);
    }
    if (dragged != entt::null) {
        dragMoved |= glm::abs(mouse.x - dragStart.x) + glm::abs(mouse.y - dragStart.y) > 3;
        findTarget(registry, player);
        if (!input.isDown(Key::MouseLeft)) {
            if (dragMoved && hasTarget) act(target, dragged);
            inWorld = dragMoved && hasTarget && target.action == ItemAction::Place;
            dragged = entt::null;
        }
    }
    lookUp(registry, player); // again, because the click can have picked another container
    makeOptions(registry, player);
    return wanted;
}

// --- Drawing

static void drawContainerIcon(Ui& ui, const entt::registry& registry, entt::entity container, glm::ivec2 position) {
    if (container == entt::null) drawIcon(ui, Icon::Ground, position);
    else if (const Item* item = registry.try_get<Item>(container)) drawIcon(ui, item->id, position);
    else drawIcon(ui, registry.get<Container>(container).hands ? Icon::Hands : Icon::Crate, position);
}

static std::string weightText(const entt::registry& registry, entt::entity entity) {
    const Container& container = registry.get<Container>(entity);
    if (container.hands) return std::format("{:.1f} kg", weightInside(registry, entity));
    return std::format("{:.1f} / {:.0f} kg", weightInside(registry, entity), container.maxWeight);
}

std::vector<std::string> InventoryScreen::describe(const entt::registry& registry, entt::entity entity) const {
    const Item& item = registry.get<Item>(entity);
    std::vector<std::string> lines{item.type().name, std::format("{}, {}", item.type().category, sizeNames[int(item.type().size)])};
    lines.push_back(item.count == 1 ? std::format("Weight: {:.2f} kg", weightOf(registry, entity))
                                    : std::format("Weight: {:.2f} kg, {:.2f} each", weightOf(registry, entity), item.type().weight));
    if (const Container* container = registry.try_get<Container>(entity)) {
        lines.push_back("Holds: " + weightText(registry, entity));
        lines.push_back(std::format("Takes items up to {}", sizeNames[int(container->largest)]));
    }
    if (!item.type().teaches.empty()) lines.push_back("Right click to read it");
    return lines;
}

void InventoryScreen::drawWindow(Ui& ui, const entt::registry& registry, entt::entity player, Side side) const {
    const Window& window = windows[side];
    drawFrame(ui, whole(side));

    // The title bar: which container this is, and how full
    std::string name = window.selected == entt::null ? "Ground" : registry.get<Container>(window.selected).name;
    drawFrame(ui, titleBar(side), barColor);
    ui.text(window.position + glm::ivec2(5, 3), (side == Carried ? "Inventory - " : "Nearby - ") + name, bright);
    if (window.selected != entt::null)
        drawTextRight(ui, window.position + glm::ivec2(windowSize.x - titleHeight - 3, 3), weightText(registry, window.selected), dim);
    ui.text(closeButton(side).position + glm::ivec2(4, 3), "x", closeButton(side).has(mouse) ? red : dim);

    // The icons of all containers
    for (int i = 0; i < int(window.containers.size()); ++i) {
        entt::entity container = window.containers[i];
        Rect place = icon(side, i);
        if (container == window.selected) drawFrame(ui, place, barColor);
        bool dropHere = dragged != entt::null && dragMoved && hasTarget && target.action == ItemAction::Put && target.container == container;
        if (dropHere) ui.box(place.position, place.size, glm::vec4(glm::vec3(target.room.count > 0 ? green : red), 0.5f));
        else if (isOver(side) && place.has(mouse)) ui.box(place.position, place.size, markColor);
        drawContainerIcon(ui, registry, container, place.position + 4);
    }

    // The heads of the columns
    glm::ivec2 head = row(side, 0).position - glm::ivec2(0, headHeight);
    ui.text(head + glm::ivec2(nameX, 2), "Name", dim);
    ui.text(head + glm::ivec2(categoryX, 2), "Category", dim);
    drawTextRight(ui, head + glm::ivec2(weightEnd, 2), "Weight", dim);
    ui.box(head + glm::ivec2(1, headHeight - 1), {listWidth - 2, 1}, barColor);

    // The items
    for (int line = 0; line < visibleRows; ++line) {
        Rect place = row(side, line);
        if (line % 2 == 1) ui.box(place.position + glm::ivec2(1, 0), place.size - glm::ivec2(2, 0), shadeColor);
        if (line + window.scroll >= int(window.items.size())) continue;

        entt::entity entity = window.items[line + window.scroll];
        const Item& item = registry.get<Item>(entity);
        bool faded = entity == dragged && dragMoved;
        bool marked = entity == menuItem || (menuItem == entt::null && dragged == entt::null && isOver(side) && place.has(mouse));
        if (marked) {
            ui.box(place.position + glm::ivec2(1, 0), place.size - glm::ivec2(2, 0), markColor);
            ui.box(place.position + glm::ivec2(1, 0), {2, rowHeight}, yellow);
        }
        drawIcon(ui, item.id, place.position + glm::ivec2(4, 1), faded ? 0.4f : 1.0f);
        ui.text(place.position + glm::ivec2(nameX, 3), item.type().name, faded ? dim : marked ? yellow : bright);
        if (item.count > 1) drawTextRight(ui, place.position + glm::ivec2(countEnd, 3), std::format("x{}", item.count), dim);
        ui.text(place.position + glm::ivec2(categoryX, 3), item.type().category, dim);
        drawTextRight(ui, place.position + glm::ivec2(weightEnd, 3), std::format("{:.1f}", weightOf(registry, entity)), dim);
    }
    if (window.items.empty()) ui.text(row(side, 0).position + glm::ivec2(nameX, 3), "Empty", dim);

    // How far the list is scrolled
    if (int count = int(window.items.size()); count > visibleRows) {
        int height = visibleRows * rowHeight;
        ui.box(row(side, 0).position + glm::ivec2(listWidth - 4, height * window.scroll / count), {2, height * visibleRows / count}, frameColor);
    }

    // The foot of the first window: everything he carries. The bar ends at the most he can take.
    glm::ivec2 foot = row(side, visibleRows).position;
    if (side == Carried) {
        const Carrier& carrier = registry.get<Carrier>(player);
        float weight = carriedWeight(registry, player);
        glm::vec4 color = weight <= carrier.comfortable() ? green : burden(registry, player) > 0.9f ? red : yellow;
        ui.text(foot + glm::ivec2(6, 3), std::format("Total {:.1f} / {:.0f} kg", weight, carrier.comfortable()), color);
        const int start = 100, width = weightEnd - start;
        ui.box(foot + glm::ivec2(start, 4), {width, 5}, barColor);
        ui.box(foot + glm::ivec2(start, 4), {int(width * glm::min(weight / carrier.most(), 1.0f)), 5}, color);
        ui.box(foot + glm::ivec2(start + int(width * carrier.comfortable() / carrier.most()), 3), {1, 7}, bright); // heavy from here on
    } else if (window.selected == entt::null) {
        ui.text(foot + glm::ivec2(6, 3), std::format("{} {} in reach", window.items.size(), window.items.size() == 1 ? "thing" : "things"), dim);
    } else {
        ui.text(foot + glm::ivec2(6, 3), std::format("Takes items up to {}", sizeNames[int(registry.get<Container>(window.selected).largest)]), dim);
    }
}

void InventoryScreen::render(Ui& ui, const entt::registry& registry, entt::entity player) const {
    for (Side side : {Carried, Nearby})
        if (windows[side].open) drawWindow(ui, registry, player, side);

    if (menuItem != entt::null) {
        menu.draw(ui);
    } else if (dragged != entt::null && dragMoved) {
        const Item& item = registry.get<Item>(dragged);
        drawIcon(ui, item.id, mouse + glm::ivec2(-5, -5), 0.8f);
        if (hasTarget && !target.room.problem.empty()) drawTooltip(ui, mouse, screen, {item.type().name, target.room.problem});
    } else if (entt::entity item = itemUnderMouse(registry); item != entt::null) {
        drawTooltip(ui, mouse, screen, describe(registry, item));
    } else {
        for (Side side : {Carried, Nearby}) // the hands, a crate or the ground
            if (int number = iconUnderMouse(side); number >= 0) {
                entt::entity container = windows[side].containers[number];
                if (container == entt::null) drawTooltip(ui, mouse, screen, {"Ground", "Everything lying in reach"});
                else drawTooltip(ui, mouse, screen, {registry.get<Container>(container).name, "Holds: " + weightText(registry, container)});
            }
    }

    if (messageSeconds > 0) {
        std::string message = fitText(this->message, screen.x - 40);
        int width = Ui::textWidth(message) + 11;
        Rect place{{screen.x / 2 - width / 2, screen.y - 40}, {width, 14}};
        drawFrame(ui, place);
        ui.text(place.position + glm::ivec2(6, 4), message, messageColor);
    }
}
