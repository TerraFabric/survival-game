#include "world_scene.h"
#include "menu_scene.h"
#include "client/player/animation.h"
#include "client/player/camera.h"
#include "client/player/other_players.h"
#include "client/player/look.h"
#include "client/player/task_bar.h"
#include <algorithm>
#include "client/ui/work_details.h"
#include "client/world/effects.h"
#include "client/world/tree_motion.h"
#include "shared/crafting.h"
#include "shared/trees.h"
#include "shared/knowledge.h"
#include <engine/animation/animator.h>
#include <engine/physics/collider.h>
#include <engine/platform/input.h>
#include <engine/renderer/renderer.h>
#include <engine/scene/components.h>
#include <engine/scene/scene_manager.h>

WorldScene::WorldScene(const GameOptions& options) : options(options), connection(options) {
    entt::entity camera = registry.create();
    registry.emplace<Transform>(camera); // the point it looks at
    registry.emplace<Camera>(camera);

    registry.emplace<Sun>(registry.create());
    registry.emplace<Fog>(registry.create());
    registry.emplace<Wind>(registry.create());

    entt::entity field = registry.create();
    registry.emplace<Transform>(field);
    // No edge lines. Thousands of tiny shadows would only be noise. The feet in it are no silhouette.
    registry.emplace<Model>(field, &grass, false, false, false, true);
}

// The simplest animation: change a value a little every frame. Multiplying by the seconds since
// the last frame makes it turn at the same speed on a slow and a fast computer.
static void spin(entt::registry& registry, float seconds) {
    for (auto [entity, transform, spin] : registry.view<Transform, Spin>().each())
        transform.angles.z += spin.speed * seconds;
}

static void blowWind(entt::registry& registry, float seconds) {
    for (auto [entity, wind] : registry.view<Wind>().each())
        wind.time += seconds; // the vertex shader does the rest
}

void WorldScene::read(Message message) {
    MessageKind kind = message.get<MessageKind>();
    if (kind == MessageKind::World) {
        entt::entity us = message.get<entt::entity>();
        copy.read(message);
        player = copy.find(us);
    } else if (kind == MessageKind::Skills) {
        readSkills(message);
    } else if (kind == MessageKind::Say) {
        inventory.say(message.getText());
    } else if (kind == MessageKind::Arrived) {
        entt::entity thing = copy.find(message.get<entt::entity>());
        if (player != entt::null && thing != entt::null) pointer.open(registry, player, thing, inventory, craftScreen, siteScreen);
    } else if (kind == MessageKind::Moves) {
        for (int left = message.get<int>(); left > 0; --left) {
            entt::entity entity = copy.find(message.get<entt::entity>());
            unsigned lastDone = message.get<unsigned>();
            double time = message.get<double>();
            PlayerState state = message.get<PlayerState>();
            Task task = message.get<Task>();
            if (message.broken()) return;
            if (entity == entt::null || !registry.all_of<Player, Transform, Collider>(entity)) continue; // the World message about him is still on its way
            task.target = copy.find(task.target);
            task.grabbing = copy.find(task.grabbing);
            task.towards = copy.find(task.towards);
            bool known = task.kind != Task::Craft || (task.recipe >= 0 && task.recipe < int(allRecipes().size()));
            if (task.kind != Task::None && known) registry.emplace_or_replace<Task>(entity, task);
            else registry.remove<Task>(entity);
            if (entity == player) ownPlayer.correct(registry, player, lastDone, state);
            else addMoment(registry, entity, time, state);
        }
    }
}

void WorldScene::readSkills(Message& message) {
    Skills skills;
    for (Skills::Skill& skill : skills.list) {
        skill.level = std::clamp(message.get<int>(), 0, maxLevel);
        skill.experience = message.get<float>();
    }
    Known known;
    for (int left = message.get<int>(); left > 0 && !message.broken(); --left) known.ids.insert(message.getText());
    if (!message.isAllRead() || player == entt::null) return;

    std::string news;
    if (const Skills* old = registry.try_get<Skills>(player)) // not the first time, or everything would be news
        for (int i = 0; i < skillCount(); ++i)
            if (skills.list[i].level > old->list[i].level)
                news += typeOf(SkillId(i)).name + " is now level " + std::to_string(skills.list[i].level) + ". ";
    if (const Known* old = registry.try_get<Known>(player)) {
        std::string learned;
        for (const std::string& id : known.ids)
            if (!old->ids.contains(id)) learned += (learned.empty() ? "" : ", ") + workName(id);
        if (!learned.empty()) news += "You can now make: " + learned;
    }
    if (!news.empty()) inventory.say(news, greenInk);
    registry.emplace_or_replace<Skills>(player, skills);
    registry.emplace_or_replace<Known>(player, known);
}

std::vector<std::string> WorldScene::leaveWarning() const {
    if (options.mode == GameOptions::JoinGame) return {"The host remembers you", "until that game closes."};
    if (options.mode == GameOptions::HostGame) return {"Nothing is saved yet, and", "your friends have to stop."};
    return {"Nothing is saved yet."};
}

void WorldScene::update(const Input& input, float seconds) {
    windowSize = input.windowSize();
    time += seconds;
    connection.update(seconds);
    for (Message& message : connection.takeMessages()) read(std::move(message));
    bool stopped = player == entt::null && input.wasPressed(Key::Escape); // while still connecting
    if (connection.hasEnded() || stopped) {
        scenes->change(std::make_unique<MenuScene>(options, stopped ? "" : connection.status()));
        return;
    }
    frameSeconds = glm::mix(frameSeconds, seconds, 0.05f);
    if (player != entt::null && connection.status().empty()) {
        const bool choosingKey = optionsScreen.isWaitingForKey(); // also in the frame where he presses it
        optionsScreen.update(input, scenes->graphics);
        if (optionsScreen.wantsToLeave()) { // deleting this scene also closes the connection, and the server if it is ours
            scenes->change(std::make_unique<MenuScene>(options, ""));
            return;
        }
        SearchField* field = choosingKey ? nullptr : typingIn();
        if (field) field->type(input);
        play(choosingKey ? input.withoutKeys() : field ? input.withoutKeyboard() : input, seconds);
    }
    spin(registry, seconds);
    blowWind(registry, seconds);
    blowAroundWindmills(particles, registry, seconds);
    for (auto [entity, wind] : registry.view<Wind>().each()) particles.update(seconds, wind);
}

SearchField* WorldScene::typingIn() {
    for (SearchField* field : {&inventory.searchOf(0), &inventory.searchOf(1), &craftScreen.search, &buildScreen.search})
        if (field->isTyping()) return field;
    return nullptr;
}

void WorldScene::play(const Input& input, float seconds) {
    Command command;
    const glm::vec2 keys(input.isDown(keyOf(Action::Right)) - input.isDown(keyOf(Action::Left)), input.isDown(keyOf(Action::Down)) - input.isDown(keyOf(Action::Up)));
    const glm::vec3 walk = wayOnScreen(registry, keys);
    command.walk = {walk.x, walk.z};
    command.run = input.isDown(keyOf(Action::Run));
    command.vault = input.wasPressed(keyOf(Action::Jump));
    command.seconds = seconds;
    // The right button looks around, unless it does something else where it went down.
    if (input.wasPressed(Key::MouseRight)) looking = !rightClickTaken;
    looking &= input.isDown(Key::MouseRight);
    if (looking && !registry.all_of<Task>(player)) { // during a Task, he looks at his work
        command.look = true;
        command.angle = angleToMouse(registry, player, input).value_or(registry.get<Transform>(player).angles.y);
    }
    glm::vec2 way = autoWalk.update(registry, player, command.run, seconds);
    if (way != glm::vec2(0) && command.walk == glm::vec2(0) && !command.vault) { // his own keys come first
        command.walk = way;
        command.automatic = true;
    }
    ownPlayer.update(registry, player, command, connection);
    showOtherPlayers(registry, seconds);
    turnSight(registry, player, seconds);

    looks.add(registry, player); // the server can have sent something new
    followPlayer(registry, registry.get<Transform>(player).position); // after moving, or the camera is a frame behind
    Hud::Button clicked = hud.update(input);
    if (clicked == Hud::Inventory) inventory.toggle();
    if (clicked == Hud::SkillList) skillsScreen.toggle();
    if (clicked == Hud::Craft) craftScreen.toggle();
    if (clicked == Hud::Build) buildScreen.toggle();
    // From the front to the back
    const bool hadMenu = buildingMenu.isOpen(); // also in the frame of the click that closes it
    bool covered = hadMenu || optionsScreen.hasMouse();
    if (std::optional<Task> task = buildingMenu.update(registry, player, input)) send(*task);
    if (std::optional<Task> task = siteScreen.update(registry, player, input, covered)) send(*task);
    covered |= siteScreen.hasMouse();
    if (std::optional<BuildingId> building = buildScreen.update(registry, player, input, covered)) {
        itemPlacer.stop();
        placer.start(*building);
    }
    covered |= buildScreen.hasMouse();
    if (std::optional<Task> task = craftScreen.update(registry, player, input, covered)) send(*task);
    covered |= craftScreen.hasMouse();
    skillsScreen.update(input, covered);
    covered |= skillsScreen.hasMouse();
    if (auto action = inventory.update(registry, player, input, seconds, covered)) {
        if (inventory.letGoInWorld()) {
            placer.stop();
            if (std::optional<ItemAction> drop = itemPlacer.dropAtMouse(registry, input, action->item)) send(*drop);
            else inventory.say(itemPlacer.why());
        } else if (action->kind == ItemAction::Place) { // first he has to choose where
            placer.stop();
            itemPlacer.start(action->item, action->count);
        } else {
            send(*action);
        }
    }
    if (std::optional<Task> task = inventory.wantedTask()) send(*task);
    bool overWindow = covered || inventory.hasMouse();
    zoomCamera(registry, overWindow ? 0 : input.wheel(), seconds); // over a list, the wheel scrolls it
    cameraTurn.update(registry, input, overWindow || hud.hasMouse(), seconds);
    followPlayer(registry, registry.get<Transform>(player).position); // again, because it depends on the tilt
    // After the camera has moved. While placing, a click in the world is only about that.
    bool overUi = overWindow || hud.hasMouse();
    bool placing = placer.isActive() || itemPlacer.isActive();
    if (input.wasPressed(Key::Escape) && !placing && !hadMenu) {
        if (optionsScreen.isOpen() || !registry.all_of<Task>(player)) optionsScreen.toggle();
        else send(Task{}); // stops everything he is doing
    }
    if (std::optional<BuildAction> action = placer.update(registry, player, input, overUi)) send(*action);
    if (std::optional<ItemAction> action = itemPlacer.update(registry, player, input, overUi)) send(*action);
    if (std::optional<Task> task = pointer.update(registry, player, input, inventory, craftScreen, siteScreen, buildingMenu, overUi || placing)) send(*task);
    rightClickTaken = overUi || placing || pointer.usesRightClick();
    animatePlayers(registry);
    moveTrees(registry, particles, seconds);
    walkThroughGrass(particles, registry, seconds);
    animate(registry, seconds);
}

// The server has other numbers for the same things.
static entt::entity serverIdOf(const entt::registry& registry, entt::entity entity) {
    return registry.valid(entity) ? registry.get<ServerId>(entity).id : entt::entity(entt::null);
}

void WorldScene::send(ItemAction action) {
    action.item = serverIdOf(registry, action.item);
    action.container = serverIdOf(registry, action.container);
    Message message(MessageKind::Item);
    message.put(action);
    connection.send(message, true);
}

void WorldScene::send(Task task) {
    task.target = serverIdOf(registry, task.target);
    Message message(MessageKind::Task);
    message.put(task);
    connection.send(message, true);
}

void WorldScene::send(BuildAction action) {
    Message message(MessageKind::Build);
    message.put(action);
    connection.send(message, true);
}

void WorldScene::render(Renderer& renderer) {
    Scene::render(renderer); // the camera, the sun and the entities
    renderer.drawGround(ground, mapSize);
    if (player != entt::null) {
        drawBlueprintSigns(renderer.ui, registry, player, windowSize, time); // first, so the windows are in front
        drawNames(renderer);
        hud.render(renderer.ui, {inventory.isOpen(), skillsScreen.isOpen(), craftScreen.isOpen(), buildScreen.isOpen()}, burden(registry, player));
        pointer.render(renderer, registry);
        placer.render(renderer, looks);
        itemPlacer.render(renderer, registry);
        inventory.render(renderer.ui, registry, player);
        if (const Skills* skills = registry.try_get<Skills>(player)) skillsScreen.render(renderer.ui, *skills);
        craftScreen.render(renderer.ui, registry, player);
        buildScreen.render(renderer.ui, registry, player);
        siteScreen.render(renderer.ui, registry, player);
        buildingMenu.render(renderer.ui);
        drawTaskBar(renderer.ui, registry, player, windowSize); // last, so no window hides it
    }
    optionsScreen.render(renderer.ui, scenes->graphics);
    if (settings().showFrameRate)
        drawTextRight(renderer.ui, {Ui::size(windowSize).x - 4, 4}, std::to_string(int(glm::round(1 / glm::max(frameSeconds, 0.0001f)))), bright);
    if (const std::string& status = connection.status(); !status.empty()) {
        glm::ivec2 size(textWidth(Font::Hand, status) + 28, 28);
        Rect place{(Ui::size(windowSize) - size) / 2, size};
        drawLabel(renderer.ui, place);
        drawText(renderer.ui, Font::Hand, place.position + glm::ivec2(14, 4), status, ink);
    }
}

// Above everyone's head, when there is more than one player.
void WorldScene::drawNames(Renderer& renderer) const {
    if (registry.view<const Player>().size() < 2) return;
    for (auto [cameraEntity, center, camera] : registry.view<const Transform, const Camera>().each())
        for (auto [entity, transform, someone] : registry.view<const Transform, const Player>().each()) {
            glm::vec3 head = transform.position + glm::vec3(0, 2.2f, 0);
            glm::ivec2 place = Ui::toUi(camera.windowAt(head, windowSize, center.position), windowSize);
            place -= glm::ivec2(Ui::textWidth(someone.name) / 2, 7);
            renderer.ui.text(place + 1, someone.name, {0, 0, 0, 0.7f}); // a shadow, to read it on any color
            renderer.ui.text(place, someone.name, entity == player ? dim : bright);
        }
}
