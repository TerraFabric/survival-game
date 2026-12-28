#include "inventory_screen.h"
#include "client/crafting/recipe_text.h"
#include "client/settings/settings.h"
#include "shared/clothes.h"
#include "shared/knowledge.h"
#include "shared/tool_care.h"
#include <algorithm>
#include <engine/platform/input.h>
#include <engine/scene/components.h>
#include <format>

// Sizes in UI pixels
static const int listWidth = 262, columnWidth = 30; // the column with the tabs is next to the paper
static const int titleHeight = 23, searchHeight = SearchField::height, headHeight = 11, rowHeight = 18, visibleRows = 7, footHeight = 26;
static const glm::ivec2 windowSize(listWidth + columnWidth, titleHeight + searchHeight + headHeight + visibleRows * rowHeight + footHeight);
static const glm::ivec2 tabSize(34, 27);

// Where the columns of a list start or end
static const int marginX = 30, iconX = 36, nameX = 56, categoryX = 160, weightEnd = listWidth - 10;

template <typename List>
static bool contains(const List& list, entt::entity entity) {
    return std::find(list.begin(), list.end(), entity) != list.end();
}

// --- Where the parts are

Rect InventoryScreen::whole(Side side) const { return {windows[side].position, windowSize}; }
Rect InventoryScreen::sheet(Side side) const {
    return {windows[side].position + glm::ivec2(side == Carried ? columnWidth : 0, 0), {listWidth, windowSize.y}};
}
Rect InventoryScreen::titleBar(Side side) const { return {sheet(side).position, {listWidth, titleHeight}}; }
Rect InventoryScreen::closeButton(Side side) const { return {sheet(side).position + glm::ivec2(listWidth - 21, 4), glm::ivec2(16)}; }
Rect InventoryScreen::searchBox(Side side) const {
    return {sheet(side).position + glm::ivec2(iconX, titleHeight), {weightEnd - iconX, searchHeight}};
}
Rect InventoryScreen::iconColumn(Side side) const { // at the outer side of each window
    int x = side == Carried ? 0 : listWidth;
    return {windows[side].position + glm::ivec2(x, titleHeight), {columnWidth, windowSize.y - titleHeight}};
}
Rect InventoryScreen::icon(Side side, int number) const {
    // Closer together when there are many, so that all of them fit.
    const int room = windowSize.y - titleHeight - tabSize.y, last = std::max(1, int(windows[side].containers.size()) - 1);
    const int step = std::min(tabSize.y + 2, room / last);
    return {iconColumn(side).position + glm::ivec2(0, number * step), {columnWidth, std::min(step, tabSize.y)}};
}
Rect InventoryScreen::row(Side side, int line) const {
    return {sheet(side).position + glm::ivec2(0, titleHeight + searchHeight + headHeight + line * rowHeight), {listWidth, rowHeight}};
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
        std::erase_if(window.items, [&](entt::entity entity) {
            const ItemType& type = registry.get<Item>(entity).type();
            return !window.search.fits(type.name + " " + type.category);
        });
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
        bool usesIt = std::any_of(recipe.materials.begin(), recipe.materials.end(), isIt) || std::any_of(recipe.tools.begin(), recipe.tools.end(), isUse) || isUse(recipe.fasterWith);
        if (!usesIt || !knows(registry, player, recipe)) continue;
        std::string problem = recipeProblem(registry, player, usable, recipe, isFar);
        options.push_back({"Make " + recipe.name, ItemAction::Put, entt::null, {problem.empty() ? 1 : 0, problem}, 0, "Make", recipe.name, recipeTip(recipe),
                           Task{Task::Craft, i, menuItem}}); // the item is where he walks to first, if it lies far away
        const int times = timesPossible(registry, usable, recipe);
        if (problem.empty() && (isFar || times > 1)) {
            Option all = options.back();
            all.inGroup = isFar ? "All" : allText(times);
            all.repeat = all.task->repeat = 1;
            options.push_back(all);
        }
    }
}

// For each part of his body that it would help.
void InventoryScreen::addTreatments(const entt::registry& registry, entt::entity player) {
    const std::optional<Treatment>& treatment = registry.get<Item>(menuItem).type().treatment;
    for (int i = 0; treatment && i < partCount(); ++i) {
        if (!treatProblem(registry, player, *treatment, PartId(i)).empty()) continue;
        const std::string name = treatmentNames[treatment->kind], &part = typeOf(PartId(i)).name;
        options.push_back({name + ": " + part, ItemAction::Put, entt::null, {1}, 0, name, part, {}, Task{Task::Treat, i, menuItem}});
    }
}

void InventoryScreen::addLampOptions(const entt::registry& registry, entt::entity player, bool isFar) {
    const LampType* type = lampTypeOf(registry, menuItem);
    if (!type || type->minutes == 0 || !registry.all_of<Lamp>(menuItem)) return;
    auto add = [&](const std::string& label, const std::string& group, const std::string& inGroup, const Task& what, const std::string& problem, const std::string& tip) {
        options.push_back({label, ItemAction::Put, entt::null, {problem.empty() ? 1 : 0, problem}, 0, group, inGroup, {tip}, what});
    };
    const bool light = !registry.get<Lamp>(menuItem).on;
    const std::vector<entt::entity> usable = usableItems(registry, player);
    add(light ? "Light" : "Put out", "", "", {Task::Light, light, menuItem}, isFar ? "" : lightProblem(registry, player, usable, menuItem, light), lampText(registry, menuItem));
    for (int i = 0; i < int(type->fuels.size()); ++i) {
        const std::string& name = typeOf(findItem(type->fuels[i].item)).name;
        add("Add " + name, "Add fuel", name, {Task::Fuel, i, menuItem}, isFar ? "" : fuelProblem(registry, player, usable, menuItem, i),
            std::format("Burns {:g} minutes", type->fuels[i].minutes));
    }
}

// Sharpening and repairing.
void InventoryScreen::addToolCare(const entt::registry& registry, entt::entity player, bool isFar) {
    const ItemType& type = registry.get<Item>(menuItem).type();
    if (!registry.all_of<Durability>(menuItem)) return;
    const std::vector<entt::entity> usable = usableItems(registry, player);
    auto add = [&](const std::string& group, const std::string& with, const Task& what, const std::string& problem, const std::vector<std::string>& tip) {
        options.push_back({group + ": " + with, ItemAction::Put, entt::null, {problem.empty() ? 1 : 0, problem}, 0, group, with, tip, what});
    };
    auto percent = [](float part) { return int(std::round(100 * part)); };
    const std::vector<SharpeningWay> ways = sharpeningWays();
    for (int i = 0; type.sharpness > 0 && i < int(ways.size()); ++i)
        add("Sharpen", ways[i].name, {Task::Sharpen, i, menuItem}, isFar ? "" : sharpenProblem(registry, player, usable, menuItem, ways[i]),
            {std::format("{:g} seconds", ways[i].how.seconds), std::format("Chance to slip: {}%", percent(slipRisk(registry, player, ways[i].how)))});
    for (int i = 0; i < int(type.repair.size()); ++i) {
        const Work::Part part = repairMaterial(type, i);
        const float gain = float(repairGain(registry, player, menuItem, i)) / float(type.durability);
        add("Repair", typeOf(part.item).name, {Task::Repair, i, menuItem}, isFar ? "" : repairProblem(registry, player, usable, menuItem, i),
            {"Uses " + partsText({part}), std::format("{}: up to {}% more", type.head.empty() ? "Condition" : "Handle", percent(gain)),
             std::format("Chance to fail: {}%", percent(repairRisk(registry, player, menuItem, i)))});
    }
}

void InventoryScreen::addSplits(const entt::registry& registry) {
    const int count = registry.get<Item>(menuItem).count;
    auto add = [&](int part, const std::string& label, const std::vector<std::string>& tip) {
        options.push_back({"Split off one", ItemAction::Split, entt::null, {1}, part, "Split", label, tip});
    };
    if (count > 1) add(1, "One", {});
    if (count > 3) add(count / 2, std::format("Half, {}", count / 2), {});
    if (count > 2) {
        splitCount = std::clamp(splitCount, 1, count - 1);
        add(splitCount, std::format("This many: {}", splitCount), {"Turn the mouse wheel to change it"});
    }
    if (!sameBeside(registry, menuItem).empty())
        options.push_back({"Join the stacks", ItemAction::Join, entt::null, {1}, 0, "", "", {"All of this kind in here become one stack"}});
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
    if (const std::optional<Meal>& meal = typeOf(id).meal) {
        std::vector<std::string> tip;
        for (const NeedAmount& less : meal->lowers) tip.push_back((less.amount > 0 ? "Less " : "More ") + typeOf(less.need).name);
        options.push_back({meal->kind == Meal::Drink ? "Drink" : meal->kind == Meal::Eat ? "Eat" : "Read", ItemAction::Eat, entt::null, {1}, 0, "", "", tip});
    }
    addTreatments(registry, player);
    addLampOptions(registry, player, isFar);
    addToolCare(registry, player, isFar);
    if (registry.all_of<Clothing>(menuItem)) {
        // He walks to the water by himself, so only being clean is a problem here. The server says it when there is no water anywhere.
        const Clothing& clothing = registry.get<Clothing>(menuItem);
        const bool isClean = clothing.dirt <= 0 && clothing.blood <= 0;
        options.push_back({"Wash", ItemAction::Put, entt::null, isClean ? Room{0, "It is already clean"} : Room{1}, 0, "", "", {"At a well"}, Task{Task::Wash, 0, menuItem}});
    }
    addRecipes(registry, player, isFar);
    int count = registry.get<Item>(menuItem).count;
    options.push_back({"Place", ItemAction::Place, entt::null, {1}, 0, "Place", "All"});
    if (count > 1) options.push_back({"Place", ItemAction::Place, entt::null, {1}, 1, "Place", "One by one"});
    addSplits(registry);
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
    if (option.task) {
        if (option.room.count > 0) task = option.task;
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
    splitCount = 2;
    menu.open(mouse);
    makeOptions(registry, player); // the menu is drawn before the next update
}

void InventoryScreen::show(const entt::registry& registry, entt::entity player, entt::entity container) {
    if (!isOpen()) toggle();
    windows[Nearby].open = true;
    windows[Nearby].selected = container;
    windows[Nearby].scroll = 0;
    windows[Nearby].search.clear();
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
    if (input.wasPressed(keyOf(Action::Inventory))) toggle();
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
    for (Window& window : windows)
        if (!window.open) window.search.clear();
    if (!isOpen() && menuItem == entt::null) {
        mouseTaken = false;
        dragged = menuItem = entt::null;
        moving = -1;
        return wanted;
    }

    lookUp(registry, player);
    makeOptions(registry, player);
    for (Side side : {Carried, Nearby})
        if (isOver(side) && menuItem == entt::null) windows[side].scroll -= input.wheel(); // lookUp() keeps it in range
    if (menuItem != entt::null)
        if (int line = menu.pick(); line >= 0 && options[line].action == ItemAction::Split) splitCount += input.wheel(); // addSplits() keeps it in range

    // Before the click, because that can close what is under the mouse.
    mouseTaken = isOver(Carried) || isOver(Nearby) || menuItem != entt::null || dragged != entt::null || moving >= 0;
    for (Side side : {Carried, Nearby}) windows[side].search.update(input, searchBox(side), mouse, isOver(side) && menuItem == entt::null);
    if (input.wasPressed(Key::MouseLeft) && !covered) click(registry);
    if (input.wasPressed(Key::MouseRight) && !covered && dragged == entt::null) {
        menuItem = itemUnderMouse(registry);
        splitCount = 2;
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
    if (const Container* container = registry.try_get<Container>(entity); container && container->maxWeight > 0) {
        lines.push_back("Holds: " + weightText(registry, entity));
        lines.push_back(std::format("Takes items up to {}", sizeNames[int(container->largest)]));
    }
    if (const std::optional<Weapon>& weapon = item.type().weapon)
        lines.push_back(std::format("Weapon: {:.0f} damage in {:.1f} s ({})", weapon->damage, weapon->seconds, typeOf(*weapon->skill).name));
    for (const std::string& text : conditionTexts(registry, entity)) lines.push_back(text);
    for (const std::string& text : clothingTexts(registry, entity)) lines.push_back(text);
    if (!item.type().teaches.empty()) lines.push_back("Right click to read it");
    return lines;
}

// Half under the paper. The one that is open sticks out more.
void InventoryScreen::drawTab(Ui& ui, const entt::registry& registry, Side side, int number) const {
    const entt::entity container = windows[side].containers[number];
    const Rect place = icon(side, number);
    const bool left = side == Carried;
    const int out = container == windows[side].selected ? 0 : 6;
    const glm::ivec2 position = place.position + glm::ivec2(left ? out : columnWidth - tabSize.x - out, 0);
    const bool dropHere = dragged != entt::null && dragMoved && hasTarget && target.action == ItemAction::Put && target.container == container;
    glm::vec4 tint(1);
    if (dropHere) tint = target.room.count > 0 ? glm::vec4(0.70f, 0.95f, 0.60f, 1) : glm::vec4(1, 0.65f, 0.55f, 1);
    else if (isOver(side) && place.has(mouse)) tint = {1, 0.92f, 0.65f, 1};
    drawFilled(ui, "tab", {position + glm::ivec2(2, 3), tabSize}, {0, 0, 0, 0.35f}, !left);
    drawFilled(ui, "tab", {position, tabSize}, tint, !left);
    drawContainerIcon(ui, registry, container, position + glm::ivec2(left ? 7 : tabSize.x - 7 - iconSize, 5));
}

void InventoryScreen::drawWindow(Ui& ui, const entt::registry& registry, entt::entity player, Side side) const {
    const Window& window = windows[side];
    const glm::ivec2 paper = sheet(side).position;
    for (int i = 0; i < int(window.containers.size()); ++i) drawTab(ui, registry, side, i);
    drawSheet(ui, sheet(side));
    drawPicture(ui, "stain", paper + glm::ivec2(listWidth - 72, windowSize.y - 68), {1, 1, 1, 0.8f});
    for (int x : {marginX - 2, marginX}) ui.box(paper + glm::ivec2(x, 5), {1, windowSize.y - 10}, glm::vec4(glm::vec3(redInk), 0.4f));

    // The title: which container this is, and how full
    std::string name = window.selected == entt::null ? "Ground" : registry.get<Container>(window.selected).name;
    drawTitle(ui, paper + glm::ivec2(iconX + 3, 0), name);
    if (window.selected != entt::null)
        drawTextRight(ui, paper + glm::ivec2(listWidth - 26, 2), weightText(registry, window.selected), softInk, Font::Hand);
    drawText(ui, Font::Hand, closeButton(side).position + glm::ivec2(5, -2), "x", closeButton(side).has(mouse) ? ink : redInk);

    window.search.draw(ui, searchBox(side), isOver(side) ? mouse : glm::ivec2(-1));

    // The heads of the columns
    glm::ivec2 head = row(side, 0).position - glm::ivec2(0, headHeight);
    ui.text(head + glm::ivec2(nameX, 2), "Name", softInk);
    ui.text(head + glm::ivec2(categoryX, 2), "Category", softInk);
    drawTextRight(ui, head + glm::ivec2(weightEnd, 2), "Weight", softInk);
    ui.box(head + glm::ivec2(4, headHeight - 1), {listWidth - 10, 1}, ruleColor);

    // The items
    for (int line = 0; line < visibleRows; ++line) {
        Rect place = row(side, line);
        ui.box(place.position + glm::ivec2(4, rowHeight - 1), {listWidth - 10, 1}, ruleColor);
        if (line + window.scroll >= int(window.items.size())) continue;

        entt::entity entity = window.items[line + window.scroll];
        const Item& item = registry.get<Item>(entity);
        bool faded = entity == dragged && dragMoved;
        bool marked = entity == menuItem || (menuItem == entt::null && dragged == entt::null && isOver(side) && place.has(mouse));
        if (marked) ui.box(place.position + glm::ivec2(marginX + 3, 0), {listWidth - marginX - 10, rowHeight - 1}, markColor);
        drawIcon(ui, item.id, place.position + glm::ivec2(iconX, 1), faded ? 0.4f : 1.0f);
        const std::string count = item.count > 1 ? std::format("x{}", item.count) : "";
        const std::string name = fitText(item.type().name, categoryX - nameX - 8 - Ui::textWidth(count), Font::Hand);
        drawText(ui, Font::Hand, place.position + glm::ivec2(nameX, -1), name, faded ? softInk : ink);
        ui.text(place.position + glm::ivec2(nameX + textWidth(Font::Hand, name) + 5, 7), count, softInk);
        ui.text(place.position + glm::ivec2(categoryX, 7), item.type().category, softInk);
        drawTextRight(ui, place.position + glm::ivec2(weightEnd, 7), std::format("{:.1f}", weightOf(registry, entity)), ink);
    }
    if (window.items.empty()) drawText(ui, Font::Hand, row(side, 0).position + glm::ivec2(nameX, -1), window.search.isEmpty() ? "Empty" : "Nothing found", softInk);

    drawScroll(ui, {row(side, 0).position, {listWidth - 5, visibleRows * rowHeight}}, window.scroll, visibleRows, int(window.items.size()));

    // The foot of the first window: everything he carries. The bar ends at the most he can take.
    glm::ivec2 foot = row(side, visibleRows).position + glm::ivec2(iconX, 1);
    if (side == Carried) {
        const Carrier& carrier = registry.get<Carrier>(player);
        float weight = carriedWeight(registry, player);
        glm::vec4 color = weight <= carrier.comfortable() ? greenInk : burden(registry, player) > 0.9f ? redInk : brownInk;
        drawText(ui, Font::Hand, foot, std::format("Total {:.1f} / {:.0f} kg", weight, carrier.comfortable()), ink);
        const int start = categoryX - iconX, width = weightEnd - categoryX;
        drawBar(ui, {foot + glm::ivec2(start, 7), {width, 8}}, weight / carrier.most(), color);
        ui.box(foot + glm::ivec2(start + int(width * carrier.comfortable() / carrier.most()), 5), {1, 12}, redInk); // heavy from here on
    } else if (window.selected == entt::null) {
        drawText(ui, Font::Hand, foot, std::format("{} {} {}", window.items.size(), window.items.size() == 1 ? "thing" : "things", window.search.isEmpty() ? "in reach" : "found"), softInk);
    } else {
        drawText(ui, Font::Hand, foot, std::format("Takes items up to {}", sizeNames[int(registry.get<Container>(window.selected).largest)]), softInk);
    }
}

void InventoryScreen::render(Ui& ui, const entt::registry& registry, entt::entity player) const {
    for (Side side : {Carried, Nearby})
        if (windows[side].open) drawWindow(ui, registry, player, side);

    if (menuItem != entt::null) {
        menu.draw(ui);
    } else if (dragged != entt::null && dragMoved) {
        const Item& item = registry.get<Item>(dragged);
        drawIcon(ui, item.id, mouse - iconSize / 2, 0.8f);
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
        std::string message = fitText(this->message, screen.x - 130, Font::Hand); // not over the buttons
        int width = textWidth(Font::Hand, message) + 24;
        Rect place{{screen.x / 2 - width / 2, screen.y - 48}, {width, 26}};
        drawLabel(ui, place);
        drawText(ui, Font::Hand, place.position + glm::ivec2(12, 3), message, messageColor);
    }
}
