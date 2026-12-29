#include "editor_scene.h"
#include "client/inventory/world_pointer.h"
#include "client/player/camera_control.h"
#include "client/scenes/menu_scene.h"
#include "client/settings/settings.h"
#include "client/ui/style.h"
#include "client/world/cutaway.h"
#include "client/world/daylight.h"
#include "client/world/lamp_glow.h"
#include "client/world/mouse_ray.h"
#include "client/world/zombie_motion.h"
#include "server/map.h"
#include "shared/items.h"
#include "shared/movement.h"
#include "shared/placing.h"
#include "shared/storeys.h"
#include <algorithm>
#include <engine/animation/animator.h>
#include <engine/platform/input.h>
#include <engine/renderer/renderer.h>
#include <engine/scene/scene_manager.h>
#include <exception>
#include <glm/gtc/constants.hpp>
#include <imgui.h>
#include <random>

// In the list of kinds, after the ones of MapThing
static const int groundKind = MapThing::kinds, roadKind = groundKind + 1, savedKind = groundKind + 2, forestKind = groundKind + 3;

// The keys for walking move it over the map.
class EditorCamera : public CameraControl {
public:
    explicit EditorCamera(const MouseUse& mouse) : CameraControl(mouse) {}

private:
    void lateUpdate(float seconds) override {
        zoom(seconds);
        turn(seconds);
        if (input().isDown(Key::Control)) return; // that is Ctrl+S
        const float speed = input().isDown(keyOf(Action::Run)) ? 40.0f : 15.0f; // units per second
        const Camera& camera = get<Camera>();
        glm::vec3 way(0);
        if (input().isDown(keyOf(Action::Up))) way -= camera.down();
        if (input().isDown(keyOf(Action::Down))) way += camera.down();
        if (input().isDown(keyOf(Action::Left))) way -= camera.right();
        if (input().isDown(keyOf(Action::Right))) way += camera.right();
        if (way == glm::vec3(0)) return;
        glm::vec3& place = get<Transform>().position;
        place += speed * seconds * glm::normalize(way);
        place.x = glm::clamp(place.x, -mapSize / 2, mapSize / 2);
        place.z = glm::clamp(place.z, -mapSize / 2, mapSize / 2);
    }
};

EditorScene::EditorScene(const GameOptions& options) : options(options), squares(registry) {
    squares.loadAround({0, 0, 0}, 0); // the time stands still here
    camera = registry.create();
    registry.emplace<Transform>(camera); // the point it looks at
    registry.emplace<Camera>(camera);
    forests = readForests();
    road.ground = findGround("asphalt");
    road.sidewalk = findGround("concrete");
    registry.emplace<Sun>(registry.create()); // no fog, to see the whole map
    registry.emplace<Wind>(registry.create());
    addBehavior<EditorCamera>(registry, camera, mouseUse);
}

void EditorScene::update(const Input& input, float seconds) {
    windowSize = input.windowSize();
    time += seconds;
    for (auto [entity, wind] : registry.view<Wind>().each()) wind.time += seconds;
    registry.get<Transform>(camera).position.y = storeyHeight * float(storey);

    updateSquares();
    showWindow();
    if (wantsToLeave) return askToLeave();
    useKeys(input);
    if (kind == roadKind) planRoad(input);
    else if (kind == forestKind) growForest(input);
    else if (kind == savedKind) copied.empty() ? markArea(input) : placeCopy(input);
    else if (ground) paintGround(input);
    else if (chosen) place(input);
    else select(input);

    looks.add(registry, entt::null);
    looks.showGlass(registry, particles);
    updateBehaviors(registry, particles, input, seconds);
    grass.grow(registry, registry.get<Camera>(camera), registry.get<Transform>(camera).position, windowSize);
    animateZombies(registry, particles, seconds);
    // What goes on top of the walls is one storey higher, so it has to be visible while he places it.
    const bool placesAbove = chosen && chosen->kind == MapThing::OfBuilding && typeOf(BuildingId(chosen->type)).overhead;
    const bool hides = hideAbove || lowWalls;
    if (hides || hidBefore) showStorey(registry, storey, hideAbove && !placesAbove, lowWalls);
    else updateParts(registry);
    hidBefore = hides;
    animate(registry, seconds);
    burn(registry, particles, hour, seconds);
    shine(registry, hour);
    for (auto [entity, wind] : registry.view<Wind>().each()) particles.update(seconds, wind);
}

// --- The window

static void showHint(const char* text) {
    ImGui::PushTextWrapPos(0); // at the edge of the window
    ImGui::TextDisabled("%s", text);
    ImGui::PopTextWrapPos();
}

void EditorScene::showWindow() {
    ImGui::SetNextWindowPos({10, 10}, ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize({360, 760}, ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Map editor")) {
        showFile();
        ImGui::SeparatorText("View");
        ImGui::SliderInt("Floor", &storey, 0, mostStoreys - 1, "%d", ImGuiSliderFlags_AlwaysClamp);
        ImGui::SetItemTooltip("Page Up and Page Down. 0 is the ground");
        ImGui::Checkbox("Hide what is above it", &hideAbove);
        ImGui::SameLine();
        ImGui::Checkbox("Low walls", &lowWalls);
        ImGui::SliderFloat("Hour", &hour, 0, 23.9f, "%.1f", ImGuiSliderFlags_AlwaysClamp);
        ImGui::SetItemTooltip("Only to see how it looks. It is not saved");
        glm::vec3& middle = registry.get<Transform>(camera).position;
        ImGui::Text("You are at %.0f, %.0f", middle.x, middle.z);
        ImGui::SetItemTooltip("In meters. The map goes from -10240 to 10240, and 0, 0 is its middle");
        ImGui::SetNextItemWidth(150);
        ImGui::InputInt2("##place", &goTo.x);
        ImGui::SameLine();
        if (ImGui::Button("Go there")) middle = clampToMap({goTo.x, middle.y, goTo.y});

        ImGui::SeparatorText("Placing and moving");
        ImGui::Checkbox("On the grid", &onGrid);
        ImGui::SetItemTooltip("Buildings go to whole steps and quarter turns, so walls fit together");
        ImGui::SameLine();
        ImGui::Checkbox("Also where it doesn't fit", &anywhere);
        if (selected != entt::null) showSelected();
        else showList();
    }
    ImGui::End();
}

void EditorScene::showFile() {
    if (ImGui::Button("Save")) save();
    ImGui::SetItemTooltip("Ctrl+S. New worlds start with it. The ones that exist only get it where nobody has been yet");
    ImGui::SameLine();
    ImGui::BeginDisabled(before.empty());
    if (ImGui::Button("Undo")) undo();
    ImGui::SetItemTooltip("Ctrl+Z");
    ImGui::EndDisabled();
    ImGui::SameLine();
    if (ImGui::Button("Start from")) ImGui::OpenPopup("start");
    ImGui::SameLine();
    if (ImGui::Button("Leave")) wantsToLeave = true;
    if (ImGui::BeginPopup("start")) { // all of these can be undone
        if (ImGui::MenuItem("The saved map", nullptr, false, hasSavedMap())) startFrom(readMap());
        if (ImGui::MenuItem("The first map")) startFrom(firstMap());
        if (ImGui::MenuItem("Nothing, an empty field")) startFrom({});
        ImGui::EndPopup();
    }
    showHint(saved ? "Everything is saved" : "There are changes that are not saved");
    if (!news.empty()) ImGui::TextWrapped("%s", news.c_str());
}

void EditorScene::showList() {
    static const char* const kindNames[] = {"Buildings", "Items", "Trees", "Plants", "Other", "Zombies", "Ground", "Road", "Saved buildings", "Forest"}; // in the order of MapThing::Kind
    ImGui::SeparatorText("Place something");
    if (ImGui::Combo("Kind", &kind, kindNames, IM_ARRAYSIZE(kindNames), IM_ARRAYSIZE(kindNames))) { // what was chosen is no longer in the list
        chosen.reset();
        ground.reset();
        roadPoints.clear();
        copied.clear();
        areaFrom = areaTo;
        buildingNames = savedBuildings();
    }
    if (kind == groundKind) return showGrounds();
    if (kind == roadKind) return showRoad();
    if (kind == savedKind) return showSavedBuildings();
    if (kind == forestKind) return showForest();
    ImGui::InputTextWithHint("##search", "Search", search, sizeof(search));
    if (kind == MapThing::OfItem) {
        ImGui::SliderInt("How many", &count, 1, 100);
        count = glm::clamp(count, 1, 1000); // Ctrl and a click on the slider lets him type any number
    }
    if (kind != MapThing::OfBuilding) ImGui::Checkbox("Turn each one differently", &randomTurn);
    showHint(chosen ? "Click in the world to place it. R turns, right click stops" : "Choose one, or click something in the world");
    const ImGuiTextFilter filter(search);
    if (ImGui::BeginChild("things"))
        for (int i = 0; i < typesOf(MapThing::Kind(kind)); ++i) {
            const MapThing thing{MapThing::Kind(kind), i};
            const std::string name = nameOf(thing);
            const bool isChosen = chosen && chosen->kind == thing.kind && chosen->type == i;
            if (filter.PassFilter(name.c_str()) && ImGui::Selectable((name + "##" + std::to_string(i)).c_str(), isChosen)) { // what comes after ## is not shown
                if (isChosen) chosen.reset();
                else chosen = thing;
            }
        }
    ImGui::EndChild();
}

static void showSize(float& size) { ImGui::SliderFloat("Size", &size, 0.5f, 40, "%.1f m", ImGuiSliderFlags_AlwaysClamp | ImGuiSliderFlags_Logarithmic); }

void EditorScene::showGrounds() {
    showSize(brushSize);
    ImGui::Checkbox("Round", &roundBrush);
    showHint(ground ? "Hold the mouse button to paint. Right click stops" : "Choose one to paint with");
    if (ImGui::BeginChild("grounds"))
        for (int i = 0; i < groundTypeCount(); ++i) {
            const GroundType& type = typeOf(GroundId(i));
            const glm::vec3 color = type.colors[type.colors.size() / 2];
            ImGui::ColorButton(("##color" + type.id).c_str(), {color.r, color.g, color.b, 1}, ImGuiColorEditFlags_NoTooltip | ImGuiColorEditFlags_NoDragDrop, {14, 14});
            ImGui::SameLine();
            const bool isChosen = ground == GroundId(i);
            if (!ImGui::Selectable((type.name + "##" + type.id).c_str(), isChosen)) continue;
            if (isChosen) ground.reset();
            else ground = GroundId(i);
        }
    ImGui::EndChild();
}

static void chooseGround(const char* label, GroundId& id) {
    if (!ImGui::BeginCombo(label, typeOf(id).name.c_str())) return;
    for (int i = 0; i < groundTypeCount(); ++i)
        if (ImGui::Selectable(typeOf(GroundId(i)).name.c_str(), id == GroundId(i))) id = GroundId(i);
    ImGui::EndCombo();
}

void EditorScene::showRoad() {
    chooseGround("Made of", road.ground);
    ImGui::SliderFloat("Width", &road.width, 1, 30, "%.1f m", ImGuiSliderFlags_AlwaysClamp);
    chooseGround("Sidewalk", road.sidewalk);
    ImGui::SliderFloat("Its width", &road.sidewalkWidth, 0, 6, road.sidewalkWidth > 0 ? "%.1f m" : "None", ImGuiSliderFlags_AlwaysClamp);
    ImGui::Combo("Line", &road.line, "None\0Dashed\0Solid\0");
    ImGui::Checkbox("Curved", &curved);
    ImGui::SameLine();
    ImGui::Checkbox("Remove trees and plants", &clearsWay);
    showHint(roadPoints.empty() ? "Click where the road starts" : "Click the next point. Right click builds it, Ctrl+Z takes the last point back, Escape stops");
}

void EditorScene::showForest() {
    if (ImGui::BeginCombo("Forest", forests[forest].name.c_str())) {
        for (int i = 0; i < int(forests.size()); ++i)
            if (ImGui::Selectable(forests[i].name.c_str(), forest == i)) forest = i;
        ImGui::EndCombo();
    }
    showSize(forestSize);
    ImGui::Checkbox("Remove them instead", &clearsForest);
    showHint("Hold the mouse button. They only grow on grass, and not next to buildings");
    if (clearsForest) return;
    ImGui::SeparatorText("How many on 10 x 10 m");
    if (ImGui::BeginChild("forest"))
        for (ForestPart& part : forests[forest].parts)
            ImGui::SliderFloat(nameOf(part.thing).c_str(), &part.amount, 0, 20, part.amount > 0 ? "%.1f" : "None", ImGuiSliderFlags_AlwaysClamp | ImGuiSliderFlags_Logarithmic);
    ImGui::EndChild();
}

void EditorScene::showSavedBuildings() {
    const glm::vec2 size = glm::abs(areaTo - areaFrom);
    if (copied.empty() && size.x > 0 && size.y > 0) {
        ImGui::Text("An area of %.0f x %.0f m, with all its floors", size.x, size.y);
        ImGui::InputTextWithHint("##name", "Its name", areaName, sizeof(areaName));
        const bool exists = std::find(buildingNames.begin(), buildingNames.end(), areaName) != buildingNames.end();
        ImGui::BeginDisabled(!nameProblem(areaName).empty());
        if (ImGui::Button(exists ? "Replace the saved one" : "Save this area")) saveArea();
        ImGui::EndDisabled();
        if (areaName[0] && !nameProblem(areaName).empty()) showHint(nameProblem(areaName).c_str());
    } else if (copied.empty()) showHint("Drag over a building in the world to save it, or choose one here to place it");
    else showHint("Click in the world to place it. R turns, right click stops");
    ImGui::Checkbox("Remove trees and plants", &clearsWay);
    if (ImGui::BeginChild("saved buildings"))
        for (const std::string& name : buildingNames) {
            if (!ImGui::Selectable(name.c_str(), copied == name)) continue;
            const bool wasChosen = copied == name;
            copied.clear();
            if (wasChosen) continue;
            try {
                copiedThings.clear();
                readBuilding(name, copiedThings);
                looks.add(copiedThings, entt::null);
                copied = name;
                copyPlace.turns = 0;
                news.clear();
            } catch (const std::exception& error) {
                news = name + ": " + error.what();
            }
        }
    ImGui::EndChild();
}

void EditorScene::showSelected() {
    const std::optional<MapThing> thing = thingOf(registry, selected);
    if (!thing) return;
    ImGui::SeparatorText(nameOf(*thing).c_str());
    const glm::vec3 position = registry.get<Transform>(selected).position;
    ImGui::Text("x %.2f, y %.2f, z %.2f", position.x, position.y, position.z);
    showHint("Drag it to move it. R turns, Delete removes, right click stops");
    if (ImGui::Button("Turn")) turnSelected(onGrid && thing->kind == MapThing::OfBuilding ? glm::half_pi<float>() : glm::pi<float>() / 8);
    ImGui::SameLine();
    if (ImGui::Button("Place more of these")) {
        chosen = thing;
        kind = thing->kind;
        angle = registry.get<Transform>(selected).angles.y;
        selected = entt::null;
        return;
    }
    ImGui::SameLine();
    if (ImGui::Button("Remove")) return removeSelected();

    if (canOpen(registry, selected)) {
        bool open = isOpen(registry, selected);
        if (ImGui::Checkbox("Open", &open)) {
            remember(position);
            setOpen(registry, selected, open);
        }
    }
    if (registry.all_of<Glass>(selected)) {
        bool broken = registry.get<Glass>(selected).broken;
        if (ImGui::Checkbox("Broken glass", &broken)) {
            remember(position);
            registry.get<Glass>(selected) = {.broken = broken};
        }
    }
    if (const Item* item = registry.try_get<Item>(selected); item && item->type().stacks()) {
        int wanted = item->count;
        if (ImGui::InputInt("How many", &wanted) && wanted >= 1 && wanted <= 1000) {
            remember(position);
            registry.get<Item>(selected).count = wanted;
        }
    }
    if (registry.all_of<Container>(selected)) showContents();
}

void EditorScene::showContents() {
    const Container& container = registry.get<Container>(selected);
    ImGui::SeparatorText("Inside");
    ImGui::Text("%.1f of %.1f kg", weightInside(registry, selected), container.maxWeight);
    entt::entity out = entt::null;
    if (ImGui::BeginChild("inside", {0, 160}, ImGuiChildFlags_Borders))
        for (entt::entity item : container.items)
            if (ImGui::Selectable((nameOf(registry.get<Item>(item)) + "##" + std::to_string(int(entt::to_integral(item)))).c_str())) out = item;
    ImGui::EndChild();
    showHint("Click one to take it out, or one below to put it in.");
    const glm::vec3 position = registry.get<Transform>(selected).position;
    if (out != entt::null) {
        remember(position);
        removeThing(registry, out);
    }

    ImGui::InputTextWithHint("##search", "Search", search, sizeof(search));
    ImGui::SliderInt("How many", &count, 1, 100);
    count = glm::clamp(count, 1, 1000);
    const ImGuiTextFilter filter(search);
    if (ImGui::BeginChild("items"))
        for (int i = 0; i < itemTypeCount(); ++i) {
            const std::string& name = typeOf(ItemId(i)).name;
            if (!filter.PassFilter(name.c_str()) || !ImGui::Selectable((name + "##" + std::to_string(i)).c_str())) continue;
            remember(position);
            news = putInContainer(registry, selected, i, count);
            if (!news.empty()) forget();
        }
    ImGui::EndChild();
}

void EditorScene::askToLeave() {
    if (saved) return scenes->change(std::make_unique<MenuScene>(options));
    ImGui::OpenPopup("Leave the map editor?");
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Always, {0.5f, 0.5f});
    if (!ImGui::BeginPopupModal("Leave the map editor?", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) return;
    ImGui::Text("There are changes that are not saved.");
    if (ImGui::Button("Save and leave")) {
        save();
        if (!saved) wantsToLeave = false; // it says why in the window
    }
    ImGui::SameLine();
    if (ImGui::Button("Leave without saving")) saved = true; // the next frame leaves
    ImGui::SameLine();
    if (ImGui::Button("Stay")) wantsToLeave = false;
    if (!wantsToLeave) ImGui::CloseCurrentPopup();
    ImGui::EndPopup();
}

// --- The keys and the mouse

static std::set<Square> squaresNear(glm::vec3 place, float around) {
    const glm::vec2 middle(place.x, place.z);
    return squaresBetween(middle - around, middle + around);
}

void EditorScene::useKeys(const Input& input) {
    if (input.isDown(Key::Control)) {
        if (input.wasPressed(Key::S)) save();
        if (input.wasPressed(Key::Z) && !holding && !painting) {
            if (roadPoints.empty()) undo();
            else roadPoints.pop_back();
        }
        return;
    }
    if (input.wasPressed(Key::PageUp)) storey = std::min(storey + 1, mostStoreys - 1);
    if (input.wasPressed(Key::PageDown)) storey = std::max(storey - 1, 0);
    if (dragging) return;
    if (input.wasPressed(Key::Escape)) roadPoints.clear();
    if (input.wasPressed(Key::Escape) || input.wasPressed(Key::MouseRight)) {
        chosen.reset();
        ground.reset();
        copied.clear();
        areaFrom = areaTo;
        marking = false;
        selected = entt::null;
    }
    if (!copied.empty() && input.wasPressed(keyOf(Action::Turn))) ++copyPlace.turns;
    const std::optional<MapThing> thing = chosen ? chosen : thingOf(registry, selected);
    if (!thing) return;
    if (input.wasPressed(keyOf(Action::Turn))) {
        const float step = onGrid && thing->kind == MapThing::OfBuilding ? glm::half_pi<float>() : glm::pi<float>() / 8;
        if (chosen) angle += step;
        else turnSelected(step);
    }
    if (!chosen && input.wasPressed(Key::Delete)) removeSelected();
}

void EditorScene::place(const Input& input) {
    const MouseRay ray = mouseRay(registry, input);
    const bool isItem = chosen->kind == MapThing::OfItem;
    const PointedSurface surface = isItem ? surfaceAt(registry, ray) : PointedSurface{ray.ground, true};
    ghost = placeOf(registry, *chosen, {surface.position, {0, angle, 0}}, onGrid);
    if (chosen->kind == MapThing::OfBuilding) { // a roof is higher than the floor we look at, so another place is under the mouse
        const std::optional<Block>& pane = typeOf(BuildingId(chosen->type)).glass; // and a window is in the wall
        glm::vec3 there = ray.at((ghost.position.y + (pane ? pane->center.y : 0) - ray.ground.y) / ray.toCamera.y);
        there.y = ray.ground.y;
        ghost = placeOf(registry, *chosen, {there, {0, angle, 0}}, onGrid);
    }
    problem = surface.onTop ? placeProblem(registry, *chosen, ghost, anywhere) : "Point at the top of something";
    showsGhost = !ImGui::GetIO().WantCaptureMouse;

    const bool pressed = input.wasPressed(Key::MouseLeft);
    if (!input.isDown(Key::MouseLeft)) painting = false;
    // Holding the button goes on with the next ones, such as for a whole floor. What is there already stops two at the same place.
    const bool paints = painting && chosen->kind == MapThing::OfBuilding && onGrid && !anywhere;
    if (!showsGhost || (!pressed && !paints)) return;
    if (!problem.empty()) {
        if (pressed) news = problem;
        return;
    }
    if (!painting) remember(ghost.position); // once for everything until he lets go
    rememberMore(ghost.position);
    painting = true;
    news.clear();
    addThing(registry, *chosen, ghost, count);
    if (randomTurn && chosen->kind != MapThing::OfBuilding) {
        static std::minstd_rand random(std::random_device{}());
        angle = std::uniform_real_distribution<float>(0, glm::two_pi<float>())(random);
    }
}

void EditorScene::paintGround(const Input& input) {
    brush(input, brushSize, roundBrush, [&](glm::vec3 place) { paint(registry, {*ground, brushSize / 2, roundBrush}, place); });
}

void EditorScene::growForest(const Input& input) {
    selected = entt::null; // or its window would be there and not the one of the forest
    brush(input, forestSize, true, [&](glm::vec3 place) {
        if (clearsForest) clearForest(registry, {place.x, place.z}, forestSize / 2);
        else plantForest(registry, forests[forest].parts, {place.x, place.z}, forestSize / 2);
    });
}

void EditorScene::brush(const Input& input, float size, bool round, const std::function<void(glm::vec3)>& use) {
    const MouseRay ray = mouseRay(registry, input);
    const glm::vec3 last = brushPlace;
    brushPlace = ray.at(-ray.ground.y / ray.toCamera.y); // on the ground, also when he looks at an upper floor
    if (!round) brushPlace = glm::round(brushPlace * float(PaintedGround::perUnit)) / float(PaintedGround::perUnit); // whole tiles, so roads are straight
    if (!ImGui::GetIO().WantCaptureMouse) drawBrush(size, round);
    const float radius = size / 2;
    if (!input.isDown(Key::MouseLeft)) painting = false;
    if (!painting && !input.wasPressed(Key::MouseLeft)) return;
    if (!painting) remember(brushPlace, radius); // once for everything until he lets go
    const glm::vec3 from = painting ? last : brushPlace; // all the way from there, because a fast mouse jumps
    if (painting && from == brushPlace) return;
    painting = true;
    news.clear();
    const int steps = std::max(int(glm::distance(from, brushPlace) / std::max(radius / 2, 0.25f)), 1);
    for (int i = 1; i <= steps; ++i) {
        const glm::vec3 place = glm::mix(from, brushPlace, float(i) / float(steps));
        rememberMore(place, radius);
        use(place);
    }
}

// Its border, on top of the world and below the windows.
void EditorScene::drawBrush(float size, bool round) {
    const Camera& view = registry.get<Camera>(camera);
    const glm::vec3 target = registry.get<Transform>(camera).position;
    std::vector<ImVec2> points;
    const int corners = round ? 40 : 4;
    for (int i = 0; i < corners; ++i) {
        const float turn = glm::two_pi<float>() * (float(i) + 0.5f) / float(corners), far = size / 2 * (round ? 1 : glm::root_two<float>());
        const glm::vec2 pixel = view.windowAt(brushPlace + far * glm::vec3(glm::cos(turn), 0, glm::sin(turn)), windowSize, target);
        points.push_back({pixel.x, pixel.y});
    }
    ImGui::GetBackgroundDrawList()->AddPolyline(points.data(), corners, IM_COL32(255, 255, 255, 200), 2.0f, ImDrawFlags_Closed);
}

static glm::vec2 besides(const std::vector<glm::vec2>& way, size_t i, float side) { // next to a point of the way
    const glm::vec2 along = glm::normalize(way[std::min(i + 1, way.size() - 1)] - way[i > 0 ? i - 1 : 0]);
    return way[i] + side * glm::vec2(-along.y, along.x);
}

void EditorScene::planRoad(const Input& input) {
    selected = entt::null; // or its window would be there and not the one of the road
    if (input.wasPressed(Key::MouseRight) && !ImGui::GetIO().WantCaptureMouse) {
        buildRoad();
        return;
    }
    const MouseRay ray = mouseRay(registry, input);
    const glm::vec3 pointed = ray.at(-ray.ground.y / ray.toCamera.y);
    glm::vec2 place(pointed.x, pointed.z);
    if (onGrid) {
        const float near = 1.5f; // units. It is hard to click a road that is exactly straight
        place = glm::round(place);
        if (!roadPoints.empty() && glm::abs(place.x - roadPoints.back().x) < near) place.x = roadPoints.back().x;
        if (!roadPoints.empty() && glm::abs(place.y - roadPoints.back().y) < near) place.y = roadPoints.back().y;
    }
    std::vector<glm::vec2> planned = roadPoints;
    if (!ImGui::GetIO().WantCaptureMouse) {
        if (planned.empty() || planned.back() != place) planned.push_back(place);
        if (input.wasPressed(Key::MouseLeft)) {
            roadPoints = planned;
            news.clear();
        }
    }

    // Its borders and its middle, on top of the world and below the windows
    const Camera& view = registry.get<Camera>(camera);
    const glm::vec3 target = registry.get<Transform>(camera).position;
    ImDrawList& draw = *ImGui::GetBackgroundDrawList();
    auto pixelOf = [&](glm::vec2 at) {
        const glm::vec2 pixel = view.windowAt({at.x, 0, at.y}, windowSize, target);
        return ImVec2(pixel.x, pixel.y);
    };
    const std::vector<glm::vec2> way = wayThrough(planned, curved);
    if (way.size() > 1)
        for (float side : {-halfWidth(road), -road.width / 2, 0.0f, road.width / 2, halfWidth(road)}) {
            std::vector<ImVec2> pixels;
            for (size_t i = 0; i < way.size(); ++i) pixels.push_back(pixelOf(besides(way, i, side)));
            draw.AddPolyline(pixels.data(), int(pixels.size()), IM_COL32(255, 255, 255, side == 0 ? 110 : 200), 2.0f);
        }
    for (glm::vec2 point : planned) draw.AddCircleFilled(pixelOf(point), 5, IM_COL32(255, 255, 255, 220));
}

void EditorScene::buildRoad() {
    const std::vector<glm::vec2> way = wayThrough(roadPoints, curved);
    roadPoints.clear();
    if (way.size() < 2) return;
    try {
        const float around = halfWidth(road) + 1, step = 16; // units
        std::set<Square> changing;
        for (size_t i = 0; i + 1 < way.size(); ++i) { // it can be longer than what is loaded. The next frame puts that away again
            const int steps = int(glm::distance(way[i], way[i + 1]) / step) + 1;
            for (int j = 0; j <= steps; ++j) {
                const glm::vec2 at = glm::mix(way[i], way[i + 1], float(j) / float(steps));
                squares.loadAround({at.x, 0, at.y}, 0);
                changing.merge(squaresNear({at.x, 0, at.y}, around));
            }
        }
        remember(changing);
        layRoad(registry, road, way);
        if (clearsWay) clearWay(registry, way, halfWidth(road));
        news.clear();
    } catch (const std::exception& error) { // a file of the map with a mistake
        news = error.what();
    }
}

void EditorScene::markArea(const Input& input) {
    selected = entt::null; // or its window would be there and not the list
    const MouseRay ray = mouseRay(registry, input);
    const glm::vec3 pointed = glm::round(ray.at(-ray.ground.y / ray.toCamera.y));
    if (!input.isDown(Key::MouseLeft)) marking = false;
    if (input.wasPressed(Key::MouseLeft)) {
        areaFrom = {pointed.x, pointed.z};
        marking = true;
        news.clear();
    }
    if (marking) areaTo = glm::clamp(glm::vec2(pointed.x, pointed.z), areaFrom - largestSaved, areaFrom + largestSaved);
    if (areaFrom == areaTo) return;
    std::vector<ImVec2> corners;
    for (glm::vec2 corner : {areaFrom, glm::vec2(areaTo.x, areaFrom.y), areaTo, glm::vec2(areaFrom.x, areaTo.y)}) {
        const glm::vec2 pixel = registry.get<Camera>(camera).windowAt({corner.x, 0, corner.y}, windowSize, registry.get<Transform>(camera).position);
        corners.push_back({pixel.x, pixel.y});
    }
    ImGui::GetBackgroundDrawList()->AddPolyline(corners.data(), 4, IM_COL32(255, 255, 255, 220), 2.0f, ImDrawFlags_Closed);
}

void EditorScene::saveArea() {
    try {
        const glm::vec2 middle = (areaFrom + areaTo) / 2.0f;
        squares.loadAround({middle.x, 0, middle.y}, 0); // he can have moved away since. The next frame puts that away again
        saveBuilding(registry, glm::min(areaFrom, areaTo), glm::max(areaFrom, areaTo), areaName);
        buildingNames = savedBuildings();
        news = std::string(areaName) + " is saved. Choose it in the list to place it.";
        areaFrom = areaTo;
        areaName[0] = 0;
    } catch (const std::exception& error) {
        news = std::string("It could not be saved. ") + error.what();
    }
}

void EditorScene::placeCopy(const Input& input) {
    selected = entt::null;
    showsCopy = !ImGui::GetIO().WantCaptureMouse;
    const MouseRay ray = mouseRay(registry, input);
    const glm::vec3 pointed = glm::round(ray.at(-ray.ground.y / ray.toCamera.y));
    copyPlace.middle = {int(pointed.x), int(pointed.z)};
    problem = copyProblem(registry, copiedThings, copyPlace);
    if (anywhere && glm::max(glm::abs(pointed.x), glm::abs(pointed.z)) < (mapSize - largestSaved) / 2) problem.clear();
    if (!showsCopy || !input.wasPressed(Key::MouseLeft)) return;
    news = problem;
    if (!problem.empty()) return;
    try {
        squares.loadAround(pointed, 0);
        remember(pointed, largestSaved / 2 + 1);
        addCopy(registry, copiedThings, copyPlace, clearsWay);
    } catch (const std::exception& error) { // a file of the map with a mistake
        news = error.what();
    }
}

void EditorScene::select(const Input& input) {
    showsGhost = painting = false;
    if (!registry.valid(selected)) selected = entt::null;
    if (input.wasPressed(Key::MouseLeft)) {
        const MouseRay ray = mouseRay(registry, input);
        selected = findUnderMouse(registry, input, true);
        if (selected == entt::null) // it doesn't know what is only there to look at
            for (auto [entity, transform, prop, model] : registry.view<const Transform, const Prop, const Model>().each())
                if (hitBox(ray, transform, model.mesh->low, model.mesh->high) > 0) selected = entity;
        if (const Animator* animator = registry.valid(selected) ? registry.try_get<Animator>(selected) : nullptr; animator && animator->hidden) selected = entt::null;
        if (!thingOf(registry, selected)) selected = entt::null;
        holding = selected != entt::null;
        if (holding) {
            dragStart = registry.get<Transform>(selected);
            pressedAt = input.mouse();
            grabbedAt = ray.at((dragStart.position.y - ray.ground.y) / ray.toCamera.y);
        }
    }
    if (holding) drag(input);
}

void EditorScene::drag(const Input& input) {
    const std::optional<MapThing> thing = thingOf(registry, selected);
    if (!thing) {
        holding = dragging = false;
        return;
    }
    const float least = 6; // window pixels. Less is only a click
    if (!dragging && input.isDown(Key::MouseLeft) && glm::distance(input.mouse(), pressedAt) > least) {
        remember(dragStart.position);
        dragging = true;
    }
    if (dragging) {
        const MouseRay ray = mouseRay(registry, input);
        Transform wanted = dragStart;
        bool onTop = true;
        if (thing->kind == MapThing::OfItem) {
            const PointedSurface surface = surfaceAt(registry, ray);
            wanted.position = surface.position;
            onTop = surface.onTop;
        } else {
            wanted.position += ray.at((dragStart.position.y - ray.ground.y) / ray.toCamera.y) - grabbedAt;
            if (thing->kind == MapThing::OfBuilding && typeOf(BuildingId(thing->type)).overhead) wanted.position.y -= storeyHeight; // it goes one up again
        }
        const Transform place = placeOf(registry, *thing, wanted, onGrid);
        rememberMore(place.position);
        moveSelected(place);
        problem = onTop ? moveProblem(registry, selected, anywhere) : "Point at the top of something";
    }
    if (input.isDown(Key::MouseLeft)) return;
    if (dragging && !problem.empty()) { // back to where it was
        moveSelected(dragStart);
        forget();
        news = problem;
    } else if (dragging) {
        news.clear();
        letItemsFall(registry); // what lay on it
    }
    holding = dragging = false;
    problem.clear();
}

void EditorScene::moveSelected(const Transform& place) {
    const Transform old = registry.get<Transform>(selected);
    const entt::entity inside = registry.all_of<Building>(selected) ? thingInOpening(registry, selected) : entt::entity(entt::null);
    if (inside != entt::null) registry.replace<Transform>(inside, place.position, registry.get<Transform>(inside).angles + place.angles - old.angles);
    registry.replace<Transform>(selected, place);
}

void EditorScene::turnSelected(float turn) {
    remember(registry.get<Transform>(selected).position);
    const Transform old = registry.get<Transform>(selected);
    moveSelected({old.position, old.angles + glm::vec3(0, turn, 0)});
    news = moveProblem(registry, selected, anywhere);
    if (news.empty()) return letItemsFall(registry);
    moveSelected(old);
    forget();
}

void EditorScene::removeSelected() {
    remember(registry.get<Transform>(selected).position);
    removeThing(registry, selected);
    selected = entt::null;
}

// --- Changes

void EditorScene::updateSquares() {
    glm::vec3& place = registry.get<Transform>(camera).position;
    try {
        std::set<Square> wanted = squaresAround(squareAt(place));
        for (Square square : squaresAround(squareAt(lastPlace))) // the ones before stay a bit longer, so going along a border doesn't load them again and again
            if (holding || farBetween(square, squareAt(place)) <= 2) wanted.insert(square); // and while he drags something, it has to be able to go back
        squares.keepOnly(wanted, 0);
        if (!holding && farBetween(squareAt(place), squareAt(lastPlace)) > 1) lastPlace = place;
    } catch (const std::exception& error) { // a file with a mistake
        news = error.what();
        place = lastPlace;
    }
}

void EditorScene::remember(glm::vec3 place, float around) { remember(squaresNear(place, around)); }

void EditorScene::remember(const std::set<Square>& changing) {
    const size_t most = 50;
    before.emplace_back();
    for (Square square : changing) before.back()[square] = squares.textOf(square, 0);
    if (before.size() > most) before.erase(before.begin());
    touched.insert(changing.begin(), changing.end());
    wasSaved = saved;
    saved = false;
}

void EditorScene::rememberMore(glm::vec3 place, float around) {
    for (Square square : squaresNear(place, around)) {
        if (!before.back().contains(square)) before.back()[square] = squares.textOf(square, 0);
        touched.insert(square);
    }
}

void EditorScene::forget() {
    before.pop_back();
    saved = wasSaved;
}

void EditorScene::undo() {
    if (before.empty()) return;
    for (const auto& [square, text] : before.back()) {
        squares.replace(square, text, 0);
        touched.insert(square);
    }
    before.pop_back();
    selected = entt::null; // everything is new
    saved = false;
    news.clear();
}

void EditorScene::startFrom(const SquareTexts& map) {
    std::set<Square> changing = touched;
    for (const auto& [square, text] : readMap()) changing.insert(square);
    for (const auto& [square, text] : map) changing.insert(square);
    remember(changing);
    for (Square square : changing) {
        const auto found = map.find(square);
        squares.replace(square, found == map.end() ? "" : found->second, 0);
    }
    selected = entt::null;
    news.clear();
}

void EditorScene::save() {
    try {
        SquareTexts texts;
        for (Square square : touched) texts[square] = squares.textOf(square, 0);
        saveMap(texts);
        touched.clear();
        saved = true;
        news = "Saved. Start a new world to play on it.";
    } catch (const std::exception& error) {
        news = std::string("It could not be saved. ") + error.what();
    }
}

// --- Drawing

static glm::vec4 ghostColor(bool fits) { return fits ? glm::vec4(0.45f, 0.90f, 0.45f, 0.6f) : glm::vec4(0.90f, 0.30f, 0.25f, 0.6f); }

void EditorScene::drawCopy(Renderer& renderer) {
    for (auto [entity, model, transform] : copiedThings.view<const Model, const Transform>().each()) {
        const Transform there = placeInCopy(transform, copyPlace);
        renderer.drawPreview(*model.mesh, there.position, there.angles, ghostColor(problem.empty()));
    }
    const glm::vec2 pixel = registry.get<Camera>(camera).windowAt({copyPlace.middle.x, 0, copyPlace.middle.y}, windowSize, registry.get<Transform>(camera).position);
    drawTooltip(renderer.ui, Ui::toUi(pixel, windowSize), Ui::size(windowSize), {problem.empty() ? copied : problem});
}

void EditorScene::render(Renderer& renderer) {
    Scene::render(renderer);
    grass.render(renderer);
    drawLampLight(renderer, registry, time);

    const glm::ivec2 screen = Ui::size(windowSize);
    if (!copied.empty()) {
        if (showsCopy) drawCopy(renderer);
        return;
    }
    if (chosen && showsGhost) {
        const glm::vec4 color = ghostColor(problem.empty());
        const Mesh* mesh = nullptr; // zombies have none, because they move
        if (chosen->kind == MapThing::OfBuilding) mesh = &looks.meshOf(BuildingId(chosen->type));
        if (chosen->kind == MapThing::OfItem) mesh = &looks.meshOf(ItemId(chosen->type));
        if (chosen->kind == MapThing::OfTree) mesh = &looks.meshOf(TreeId(chosen->type));
        if (chosen->kind == MapThing::OfPlant) mesh = &looks.meshOf(PlantId(chosen->type));
        if (chosen->kind == MapThing::OfProp) mesh = &looks.meshOf(Prop::Kind(chosen->type));
        if (mesh) renderer.drawPreview(*mesh, ghost.position, ghost.angles, color);
    }
    const std::optional<MapThing> thing = thingOf(registry, selected);
    if (const Model* model = thing ? registry.try_get<Model>(selected) : nullptr) {
        const Transform& transform = registry.get<Transform>(selected);
        renderer.drawOutline(*model->mesh, transform.position, transform.angles, 1);
    }
    // The name of what he places or has selected, or why it can't be there
    const std::string text = !problem.empty() && (showsGhost || dragging) ? problem : chosen && showsGhost ? nameOf(*chosen) : thing ? nameOf(*thing) : "";
    if (text.empty()) return;
    const Transform& place = chosen ? ghost : registry.get<Transform>(selected);
    const glm::vec2 pixel = registry.get<Camera>(camera).windowAt(place.position, windowSize, registry.get<Transform>(camera).position);
    drawTooltip(renderer.ui, Ui::toUi(pixel, windowSize), screen, {text});
}
