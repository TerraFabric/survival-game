#include "world_scene.h"
#include "menu_scene.h"
#include "client/player/animation.h"
#include "client/player/other_players.h"
#include "client/player/player_camera.h"
#include "client/player/player_look.h"
#include "client/player/player_movement.h"
#include "client/player/task_bar.h"
#include <algorithm>
#include <cmath>
#include "client/ui/work_details.h"
#include "client/world/cutaway.h"
#include "client/world/daylight.h"
#include "client/world/effects.h"
#include "client/world/lamp_glow.h"
#include "client/world/person_look.h"
#include "client/world/tree_motion.h"
#include "client/world/zombie_motion.h"
#include "shared/crafting.h"
#include "shared/trees.h"
#include "shared/knowledge.h"
#include "shared/lamps.h"
#include "shared/professions.h"
#include <engine/animation/animator.h>
#include <engine/physics/collider.h>
#include <engine/platform/input.h>
#include <engine/renderer/renderer.h>
#include <engine/scene/behavior.h>
#include <engine/scene/components.h>
#include <engine/scene/scene_manager.h>

WorldScene::WorldScene(const GameOptions& options) : options(options), connection(options) {
    camera = registry.create();
    registry.emplace<Transform>(camera); // the point it looks at
    registry.emplace<Camera>(camera);

    registry.emplace<Sun>(registry.create());
    registry.emplace<Fog>(registry.create());
    registry.emplace<Wind>(registry.create());

    field = registry.create();
    registry.emplace<Transform>(field);
}

void WorldScene::growGrass() {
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
    // No edge lines. Thousands of tiny shadows would only be noise. The feet in it are no silhouette.
    Model blades{grass.get(), false, false, false};
    blades.facesCamera = true;
    registry.emplace_or_replace<Model>(field, blades);
}

void WorldScene::openClosestDoor() {
    entt::entity closest = entt::null;
    const glm::vec3 feet = registry.get<Transform>(player).position;
    auto far = [&](entt::entity door) { return glm::distance(registry.get<Transform>(door).position, feet); };
    for (auto [entity, door, transform] : registry.view<const Door, const Transform>().each())
        if (isInReach(registry, player, entity) && (closest == entt::null || far(entity) < far(closest))) closest = entity;
    if (closest != entt::null) send(Task{Task::Door, !registry.get<Door>(closest).open, closest});
}

void WorldScene::read(Message message) {
    MessageKind kind = message.get<MessageKind>();
    if (kind == MessageKind::World) {
        entt::entity us = message.get<entt::entity>();
        copy.read(message);
        growGrass();
        player = copy.find(us);
        if (player != entt::null && !findBehavior<PlayerMovement>(registry, player)) { // the first time
            addBehavior<PlayerLook>(registry, player, mouseUse);
            addBehavior<PlayerMovement>(registry, player, connection);
            addBehavior<PlayerCamera>(registry, camera, player, mouseUse);
        }
    } else if (kind == MessageKind::Skills) {
        readSkills(message);
    } else if (kind == MessageKind::Say) {
        inventory.say(message.getText());
    } else if (kind == MessageKind::Arrived) {
        entt::entity thing = copy.find(message.get<entt::entity>());
        if (player != entt::null && thing != entt::null) pointer.open(registry, player, thing, inventory, craftScreen, siteScreen);
    } else if (kind == MessageKind::Moves) {
        if (double now = message.get<double>(); std::isfinite(now)) days = now;
        for (int left = message.get<int>(); left > 0; --left) {
            entt::entity entity = copy.find(message.get<entt::entity>());
            unsigned lastDone = message.get<unsigned>();
            double time = message.get<double>();
            PlayerState state = message.get<PlayerState>();
            Task task = message.get<Task>();
            if (message.broken()) return;
            state.attacking &= state.attack.way >= Weapon::Swing && state.attack.way <= Weapon::Shove && state.attack.seconds > 0;
            if (entity == entt::null || !registry.all_of<Player, Transform, Collider>(entity)) continue; // the World message about him is still on its way
            task.target = copy.find(task.target);
            task.grabbing = copy.find(task.grabbing);
            task.towards = copy.find(task.towards);
            bool known = task.kind != Task::Craft || (task.recipe >= 0 && task.recipe < int(allRecipes().size()));
            if (task.kind != Task::None && known) registry.emplace_or_replace<Task>(entity, task);
            else registry.remove<Task>(entity);
            if (entity == player) findBehavior<PlayerMovement>(registry, player)->correct(lastDone, state);
            else addMoment(registry, entity, time, state);
        }
        while (message.get<bool>()) {
            const entt::entity entity = copy.find(message.get<entt::entity>());
            const ZombieState state = message.get<ZombieState>();
            if (message.broken()) return;
            if (entity == entt::null || !registry.all_of<Zombie, Transform>(entity) || registry.all_of<Corpse>(entity)) continue;
            setState(registry, entity, state);
        }
    }
}

void WorldScene::readSkills(Message& message) {
    Profession profession;
    if (const int id = message.get<int>(); id >= 0 && id < professionCount()) profession.id = ProfessionId(id);
    Skills skills;
    for (Skills::Skill& skill : skills.list) {
        skill.level = std::clamp(message.get<int>(), 0, maxLevel);
        skill.experience = message.get<float>();
    }
    Known known;
    for (int left = message.get<int>(); left > 0 && !message.broken(); --left) known.ids.insert(message.getText());
    Condition condition;
    for (float& need : condition.needs) {
        need = message.get<float>();
        need = need > 0 ? std::min(need, mostNeed) : 0; // also when it is not a number
    }
    for (int i = 0; i < needCount(); ++i) condition.levels[i] = std::clamp(message.get<int>(), -1, int(typeOf(NeedId(i)).levels.size()) - 1);
    Health health;
    health.whole = message.get<float>();
    health.whole = health.whole > 0 ? std::min(health.whole, mostHealth) : 0;
    health.lived = message.get<float>();
    if (!std::isfinite(health.lived)) health.lived = 0;
    health.hits = message.get<int>();
    for (float& left : health.left) {
        left = message.get<float>();
        left = left > 0 ? std::min(left, 1.0f) : 0;
    }
    for (Health::Cover& cover : health.covers) {
        cover = message.get<Health::Cover>();
        if (cover.item >= itemTypeCount()) cover.item = -1;
    }
    for (int left = message.get<int>(); left > 0 && !message.broken(); --left) {
        const Wound wound = message.get<Wound>();
        const bool known = int(wound.id) >= 0 && int(wound.id) < woundTypeCount() && int(wound.part) >= 0 && int(wound.part) < partCount();
        if (known && std::isfinite(wound.left) && std::isfinite(wound.infection)) health.wounds.push_back(wound);
    }
    if (!message.isAllRead() || player == entt::null) return;

    std::string news;
    const Profession* before = registry.try_get<Profession>(player);
    const bool isSame = before && before->id == profession.id; // the first time, and with a new profession, everything would be news
    if (const Skills* old = registry.try_get<Skills>(player); old && isSame)
        for (int i = 0; i < skillCount(); ++i)
            if (skills.list[i].level > old->list[i].level)
                news += typeOf(SkillId(i)).name + " is now level " + std::to_string(skills.list[i].level) + ". ";
    if (const Known* old = registry.try_get<Known>(player); old && isSame) {
        std::string learned;
        for (const std::string& id : known.ids)
            if (!old->ids.contains(id)) learned += (learned.empty() ? "" : ", ") + workName(id);
        if (!learned.empty()) news += "You can now make: " + learned;
    }
    if (!news.empty()) inventory.say(news, greenInk);
    if (const Health* old = registry.try_get<Health>(player); old && health.hits > old->hits && !health.wounds.empty()) {
        const Wound& newest = health.wounds.back();
        inventory.say(typeOf(newest.part).name + ": " + woundText(health, newest));
    }
    registry.emplace_or_replace<Health>(player, health);
    registry.emplace_or_replace<Profession>(player, profession);
    registry.emplace_or_replace<Skills>(player, skills);
    registry.emplace_or_replace<Known>(player, known);
    registry.emplace_or_replace<Condition>(player, condition);
}

std::vector<std::string> WorldScene::leaveWarning() const {
    if (options.mode == GameOptions::JoinGame) return {"The host keeps your things", "until you come back."};
    if (options.mode == GameOptions::HostGame) return {"The world is saved, but", "your friends have to stop."};
    return {"The world is saved."};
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
    for (auto [entity, wind] : registry.view<Wind>().each()) wind.time += seconds; // the vertex shader does the rest
    if (player != entt::null && connection.status().empty()) {
        const bool choosingKey = optionsScreen.isWaitingForKey(); // also in the frame where he presses it
        optionsScreen.update(input, scenes->graphics);
        if (optionsScreen.wantsToLeave()) { // deleting this scene also closes the connection, and the server if it is ours
            scenes->change(std::make_unique<MenuScene>(options, ""));
            return;
        }
        SearchField* field = choosingKey ? nullptr : typingIn();
        if (field) field->type(input);
#ifndef NDEBUG // so it is not in the Release build that friends get
        if (options.mode != GameOptions::JoinGame) // the server only listens to who runs the world
            if (std::optional<DebugAction> action = debugWindow.update(registry, player, input, hourOf(days))) send(*action);
#endif
        const Input forGame = choosingKey || debugWindow.usedClick() ? input.withoutKeys() : field ? input.withoutKeyboard() : input;

        looks.add(registry, player); // first, because the server can have sent something new
        const Input forWorld = isChoosing() ? forGame.withoutKeys() : forGame;
        updateBehaviors(registry, particles, forWorld, seconds); // our player, the camera, and special things such as a windmill
        showOtherPlayers(registry, seconds);
        animatePlayers(registry, seconds);
        animateZombies(registry, particles, seconds);
        cutAway(registry, player);
        updateInterface(forGame, seconds); // after the camera has moved, because it asks what is under the mouse

        moveTrees(registry, particles, seconds);
        walkThroughGrass(particles, registry, seconds);
        animate(registry, seconds);
        burn(registry, particles, seconds);
        shine(registry, hourOf(days));
        asleep = glm::mix(asleep, isAsleep(registry, player) ? 1.0f : 0.0f, 1 - glm::exp(-3 * seconds));
    }
    for (auto [entity, wind] : registry.view<Wind>().each()) particles.update(seconds, wind);
}

SearchField* WorldScene::typingIn() {
    for (SearchField* field : {&inventory.searchOf(0), &inventory.searchOf(1), &craftScreen.search, &buildScreen.search})
        if (field->isTyping()) return field;
    return nullptr;
}

bool WorldScene::isChoosing() const {
    const Profession* profession = registry.try_get<Profession>(player); // the server sends it a moment after the world
    return profession && !profession->id;
}

void WorldScene::updateInterface(const Input& input, float seconds) {
    if (registry.get<Player>(player).dead) { // only the options still work
        placer.stop();
        itemPlacer.stop();
        if (input.wasPressed(Key::Escape)) optionsScreen.toggle();
        if (deathScreen.update(input, seconds, optionsScreen.hasMouse())) connection.send(Message(MessageKind::Again), true);
        mouseUse = {true, true, true};
        return;
    }
    deathScreen.reset();
    if (isChoosing()) { // the same here
        if (input.wasPressed(Key::Escape)) optionsScreen.toggle();
        if (professionScreen.update(input, optionsScreen.hasMouse())) {
            Message message(MessageKind::Profession);
            message.put(professionScreen.chosen());
            message.putText(professionScreen.chosenName());
            connection.send(message, true);
        }
        const NewSurvivor& survivor = professionScreen.chosen();
        TryOn& tried = registry.get_or_emplace<TryOn>(player);
        tried.look = survivor.look;
        tried.clothes.clear();
        for (int item : survivor.clothes)
            if (item >= 0) tried.clothes.push_back({ItemId(item), {}});
        tried.angle += 0.7f * seconds; // turns around slowly
        tried.at = professionScreen.middleOfRest();
        mouseUse = {true, true, true};
        return;
    }
    registry.remove<TryOn>(player);
    if (input.wasPressed(keyOf(Action::OpenDoor))) openClosestDoor();
    Hud::Button clicked = hud.update(input, registry.try_get<Condition>(player), seconds);
    if (clicked == Hud::Inventory) inventory.toggle();
    if (clicked == Hud::SkillList) skillsScreen.toggle();
    if (clicked == Hud::Craft) craftScreen.toggle();
    if (clicked == Hud::Build) buildScreen.toggle();
    if (clicked == Hud::Body) healthScreen.toggle();
    // From the front to the back
    const bool hadMenu = buildingMenu.isOpen() || healthScreen.hasMenu(); // also in the frame of the click that closes it
    bool covered = buildingMenu.isOpen() || optionsScreen.hasMouse();
    if (std::optional<Task> task = buildingMenu.update(registry, player, input)) send(*task);
    if (std::optional<Task> task = healthScreen.update(registry, player, input, covered)) send(*task);
    covered |= healthScreen.hasMouse();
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
    const bool overWindow = covered || inventory.hasMouse(), overUi = overWindow || hud.hasMouse();
    // While placing, a click in the world is only about that.
    bool placing = placer.isActive() || itemPlacer.isActive();
    if (input.wasPressed(Key::Escape) && !placing && !hadMenu) {
        if (optionsScreen.isOpen() || !registry.all_of<Task>(player)) optionsScreen.toggle();
        else send(Task{}); // stops everything he is doing
    }
    if (std::optional<BuildAction> action = placer.update(registry, player, input, overUi)) send(*action);
    if (std::optional<ItemAction> action = itemPlacer.update(registry, player, input, overUi)) send(*action);
    const bool aiming = findBehavior<PlayerLook>(registry, player)->angle().has_value(); // then a click hits, and does nothing else
    if (std::optional<Task> task = pointer.update(registry, player, input, inventory, craftScreen, siteScreen, buildingMenu, buildScreen.isOpen(), overUi || placing || aiming)) send(*task);
    mouseUse = {overWindow, overUi, overUi || placing || pointer.usesRightClick()};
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

void WorldScene::send(const DebugAction& action) {
    Message message(MessageKind::Debug);
    message.put(action);
    connection.send(message, true);
}

void WorldScene::render(Renderer& renderer) {
    Scene::render(renderer); // the camera, the sun and the entities
    renderer.drawGround(ground, mapSize);
    drawLampLight(renderer, registry, time);
    if (asleep > 0.01f) renderer.ui.box({0, 0}, Ui::size(windowSize) + 1, {0.01f, 0.02f, 0.05f, 0.75f * asleep}); // below the interface
    const float light = player != entt::null ? lightAt(registry, registry.get<Transform>(player).position) : 0;
    renderer.ui.setLight(paperLight(darkness(hourOf(days)) * (1 - 0.7f * light))); // he reads better next to a fire
    if (player != entt::null && registry.get<Player>(player).dead) {
        const Health* health = registry.try_get<Health>(player);
        deathScreen.render(renderer.ui, health ? health->lived : 0);
    } else if (player != entt::null && isChoosing()) {
        professionScreen.render(renderer.ui);
    } else if (player != entt::null) {
        drawBlueprintSigns(renderer.ui, registry, player, windowSize, time); // first, so the windows are in front
        drawNames(renderer);
        hud.render(renderer.ui, {inventory.isOpen(), skillsScreen.isOpen(), craftScreen.isOpen(), buildScreen.isOpen(), healthScreen.isOpen()}, burden(registry, player), registry.try_get<Condition>(player));
        pointer.render(renderer, registry);
        placer.render(renderer, looks);
        itemPlacer.render(renderer, registry);
        inventory.render(renderer.ui, registry, player);
        if (const Skills* skills = registry.try_get<Skills>(player)) skillsScreen.render(renderer.ui, *skills);
        craftScreen.render(renderer.ui, registry, player);
        buildScreen.render(renderer.ui, registry, player);
        siteScreen.render(renderer.ui, registry, player);
        if (const Health* health = registry.try_get<Health>(player)) healthScreen.render(renderer.ui, *health);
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
    renderer.ui.setLight(glm::vec3(1)); // the menu has its own
}

// Above everyone's head.
void WorldScene::drawNames(Renderer& renderer) const {
    for (auto [cameraEntity, center, camera] : registry.view<const Transform, const Camera>().each())
        for (auto [entity, transform, someone] : registry.view<const Transform, const Player>().each()) {
            if (someone.dead || registry.all_of<TryOn>(entity)) continue; // he is still choosing one
            if (const Animator* animator = registry.try_get<Animator>(entity); animator && animator->hidden) continue; // on a floor above us
            glm::vec3 head = transform.position + glm::vec3(0, 2.2f, 0);
            glm::ivec2 place = Ui::toUi(camera.windowAt(head, windowSize, center.position), windowSize);
            place -= glm::ivec2(Ui::textWidth(someone.name) / 2, 12); // just below the bar, see task_bar.cpp
            renderer.ui.text(place + 1, someone.name, {0, 0, 0, 0.7f}); // a shadow, to read it on any color
            renderer.ui.text(place, someone.name, entity == player ? dim : bright);
        }
}
