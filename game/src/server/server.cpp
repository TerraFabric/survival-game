#include "server.h"
#include "accidents.h"
#include "combat.h"
#include "debug_actions.h"
#include "falling_trees.h"
#include "zombies.h"
#include "shared/building.h"
#include "shared/clothes.h"
#include "shared/combat.h"
#include "shared/components.h"
#include "shared/placing.h"
#include "shared/plants.h"
#include "shared/storeys.h"
#include "shared/movement.h"
#include "shared/crafting.h"
#include "shared/items.h"
#include "shared/knowledge.h"
#include "shared/lamps.h"
#include "shared/needs.h"
#include "shared/player.h"
#include "shared/professions.h"
#include "shared/trees.h"
#include <algorithm>
#include <cmath>
#include <engine/physics/collider.h>
#include <engine/scene/components.h>
#include <utility>

Server::Server(const std::string& file) : Server(file.empty() ? SavedWorld{.days = firstMorning} : readWorldFile(file)) {}

Server::Server(SavedWorld world) : squares(registry, std::move(world.squares)), people(std::move(world.people)), days(world.days) {}

std::string Server::save() const {
    SavedWorld world{days, people, squares.allTexts(days)};
    for (const auto& [number, client] : clients) world.people[client.id] = savePlayer(registry, client.player);
    return writeWorldFile(world);
}

// --- Coming and going

// Only letters that everyone can draw, and not too many. Without any, he gets a number.
static std::string cleanName(const std::string& wanted, int number) {
    std::string name;
    for (char letter : wanted)
        if (letter >= ' ' && letter <= '~' && name.size() < longestPlayerName && !(name.empty() && letter == ' ')) name += letter;
    while (!name.empty() && name.back() == ' ') name.pop_back();
    return name.empty() ? newPlayer(number).name : name;
}

std::optional<Goodbye> Server::join(int client, const std::string& id, bool runsWorld) {
    if (clientOf(id)) return AlreadyPlaying;
    if (int(clients.size()) >= maxPlayers) return GameFull;
    if (!people.contains(id)) {
        int number = int(people.size()) + 1;
        people[id] = newPlayer(number);
    }
    squares.loadAround(people[id].position, days); // first, because he looks for a free place there
    clients[client] = {.player = restorePlayer(registry, people[id]), .id = id, .runsWorld = runsWorld};
    registry.emplace<PlayerTasks>(clients[client].player, registry, clients[client].player);
    changed = true;
    return {};
}

// He leaves the world with everything he carries, and gets it back when he joins again.
void Server::leave(int client) {
    auto found = clients.find(client);
    if (found == clients.end()) return; // he was never let in
    people[found->second.id] = savePlayer(registry, found->second.player);
    removePlayer(registry, found->second.player);
    clients.erase(found);
    changed = true;
}

std::optional<int> Server::clientOf(const std::string& id) const {
    for (const auto& [number, client] : clients)
        if (client.id == id) return number;
    return {};
}

float Server::silence(int client) const { return clients.at(client).silence; }

// --- What the clients send

// Anyone can send anything, so nothing is used before it is checked. A message never says who it is from:
// we know that from the connection, so nobody can send one for another player.
bool Server::receive(int number, Message message) {
    auto found = clients.find(number);
    if (found == clients.end()) return true; // he was just sent away
    Client& client = found->second;
    client.silence = 0;
    if (++client.messages > 1000) return false; // a normal game sends a few, or some hundreds after we were busy

    MessageKind kind = message.get<MessageKind>();
    if (kind == MessageKind::Commands) return receiveCommands(client, message);
    const bool dead = registry.get<Player>(client.player).dead;
    if (kind == MessageKind::Again) {
        if (!message.isAllRead()) return false;
        if (!dead) return true; // a second click
        squares.loadAround(newPlayer(0).position, days);
        startAgain(registry, client.player);
        client.newSkills = changed = true;
        sendSkills(); // at once, so he can choose a profession before he sees the world
        return true;
    }
    const bool choosing = !registry.get<Profession>(client.player).id;
    if (kind == MessageKind::Profession) {
        const NewSurvivor survivor = message.get<NewSurvivor>();
        const std::string name = message.getText();
        if (!message.isAllRead() || !isValid(survivor)) return false;
        if (dead || !choosing) return true; // a second click
        startAs(registry, client.player, survivor);
        Player& player = registry.get<Player>(client.player);
        player.name = cleanName(name, player.number);
        client.newSkills = changed = true;
        sendSkills();
        return true;
    }
    if ((dead || choosing) && (kind == MessageKind::Task || kind == MessageKind::Build || kind == MessageKind::Item || kind == MessageKind::Debug)) return true; // sent before he knew that he has to wait
    if (kind == MessageKind::Task) {
        Task task = message.get<Task>();
        if (!message.isAllRead() || task.kind < Task::None || task.kind > Task::Open) return false;
        if (task.kind == Task::Craft && (task.recipe < 0 || task.recipe >= int(allRecipes().size()))) return false;
        if (task.kind == Task::Open && openNow(client, task)) return true;
        if (task.kind == Task::None) tasksOf(client).stopAll();
        else tasksOf(client).add(task);
        return true;
    }
    if (kind == MessageKind::Build) {
        BuildAction action = message.get<BuildAction>();
        if (!message.isAllRead()) return false;
        if (action.building < 0 || action.building >= buildingTypeCount() || action.turns < 0 || action.turns > 3) return false;
        if (action.storey < 0 || action.storey >= mostStoreys) return false;
        if (!std::isfinite(action.position.x) || !std::isfinite(action.position.y)) return false;
        build(client.player, action);
        return true;
    }
    if (kind == MessageKind::Debug) {
        const DebugAction action = message.get<DebugAction>();
        if (!client.runsWorld || !message.isAllRead() || !isValid(action)) return false;
        debug(client, action);
        return true;
    }
    if (kind != MessageKind::Item) return false;
    ItemAction action = message.get<ItemAction>();
    if (!message.isAllRead() || action.kind < ItemAction::Put || action.kind > ItemAction::Eat) return false;
    bool finite = std::isfinite(action.angle);
    for (int axis = 0; axis < 3; ++axis) finite &= std::isfinite(action.position[axis]);
    if (!finite || action.count < 0) return false;
    tasksOf(client).add(action);
    return true;
}

void Server::debug(Client& client, const DebugAction& action) {
    if (action.kind == DebugAction::GoTo) squares.loadAround(clampToMap(action.position), days);
    if (action.kind == DebugAction::AddZombie && !isAllLoadedAround(registry, clampToMap(action.position))) return;
    if (action.kind == DebugAction::SetHour) days = std::floor(days) + action.amount / 24;
    else carryOut(registry, client.player, action);
    if (action.kind == DebugAction::GoTo) {
        tasksOf(client).stopAll();
        client.standing = registry.get<Transform>(client.player).position.y; // or it would count as a fall
        client.fallsOff = -1;
    }
    client.newSkills = changed = true;
    sendSkills(); // at once, so the window shows what it did
}

bool Server::receiveCommands(Client& client, Message& message) {
    // Each message repeats the commands that we have not answered yet, in case the one before it got lost.
    unsigned number = message.get<unsigned>();
    int count = message.get<unsigned char>();
    if (count > mostUnanswered) return false;
    for (int i = 0; i < count; ++i, ++number) {
        Command command = message.getCommand();
        if (message.broken()) return false;
        if (number <= client.lastReceived) continue;
        for (int axis = 0; axis < 2; ++axis) command.walk[axis] = std::isfinite(command.walk[axis]) ? std::clamp(command.walk[axis], -2.0f, 2.0f) : 0;
        if (glm::length(command.walk) < 0.5f) command.walk = {0, 0}; // the keys give 1, or a bit more for two of them
        if (!std::isfinite(command.angle)) command.angle = 0;
        command.seconds = std::isfinite(command.seconds) ? std::clamp(command.seconds, 0.0f, 0.1f) : 0;
        client.waiting.push_back({number, command});
        client.lastReceived = number;
    }

    // Too far behind, such as after this computer was busy: skip the oldest. His own game will notice and correct him.
    float seconds = 0;
    for (const Numbered& waiting : client.waiting) seconds += waiting.command.seconds;
    while (seconds > 0.5f || client.waiting.size() > 100) {
        seconds -= client.waiting.front().command.seconds;
        client.lastDone = client.waiting.front().number;
        client.waiting.pop_front();
    }
    return message.isAllRead();
}

void Server::build(entt::entity player, const BuildAction& action) {
    BuildingId id = BuildingId(action.building);
    const Transform place = snapToOpening(registry, id, placeOnGrid(id, action.position, action.turns, action.storey));
    if (!knows(registry, player, typeOf(id)) || !placeProblem(registry, id, place).empty()) return;
    addBlueprint(registry, id, place, registry.get<Player>(player).number);
    changed = true;
}

// A door or window doesn't have to wait for him to stand still, so he can open one while he runs away.
bool Server::openNow(const Client& client, const Task& task) {
    if (!registry.valid(task.target) || !registry.all_of<Building, Transform>(task.target) || !canOpen(registry, task.target)) return false;
    if (!openProblem(registry, client.player, task.target).empty() || (!task.recipe && isSomeoneInOpening(registry, task.target))) return false;
    setOpen(registry, task.target, task.recipe != 0);
    changed = true;
    return true;
}

void Server::openDoorAhead(entt::entity player, glm::vec2 way) {
    const glm::vec3 feet = registry.get<Transform>(player).position;
    for (auto [entity, door, transform] : registry.view<Door, Transform>().each()) {
        const glm::vec3 there = transform.position - feet;
        if (door.open || glm::abs(there.y) > 1 || glm::length(glm::vec2(there.x, there.z)) > 1) continue;
        if (glm::dot(glm::vec2(there.x, there.z), way) <= 0) continue; // behind him
        setOpen(registry, entity, true);
        changed = true;
        return; // the list has changed
    }
}

// --- What a player is told

PlayerTasks& Server::tasksOf(const Client& client) { return registry.get<PlayerTasks>(client.player); }

void Server::tellNews(Client& client) {
    const PlayerTasks::News news = tasksOf(client).takeNews();
    changed |= news.worldChanged;
    client.newSkills |= news.newSkills;
    for (const std::string& text : news.texts) say(client, text);
    for (entt::entity thing : news.arrivedAt) {
        Message message(MessageKind::Arrived);
        message.put(thing);
        send(client, message);
    }
}

void Server::say(const Client& client, const std::string& text) {
    Message message(MessageKind::Say);
    message.putText(text);
    send(client, message);
}

void Server::send(const Client& client, const Message& message) {
    for (const auto& [number, other] : clients)
        if (other.player == client.player) letters.push_back({number, message, true});
}

// --- Moving the world

// Around each player it is always loaded. He keeps a square a bit longer, so walking along a border doesn't load it again and again.
void Server::updateSquares() {
    std::set<Square> wanted;
    for (auto& [number, client] : clients) {
        const Square here = squareAt(registry.get<Transform>(client.player).position);
        const std::set<Square> before = client.squares;
        std::erase_if(client.squares, [&](Square square) { return farBetween(square, here) > 2; });
        client.squares.merge(squaresAround(here));
        changed |= client.squares != before;
        wanted.insert(client.squares.begin(), client.squares.end());
    }
    squares.keepOnly(wanted, days);
    // Someone who walks to another square can come into sight, or go out of it.
    auto check = [&](entt::entity entity, const Transform& transform) {
        const Square now = squareAt(transform.position);
        if (const Square* before = registry.try_get<Square>(entity); before && *before == now) return;
        registry.emplace_or_replace<Square>(entity, now);
        changed = true;
    };
    for (auto [entity, player, transform] : registry.view<const Player, const Transform>(entt::exclude<Corpse>).each()) check(entity, transform);
    for (auto [entity, zombie, transform] : registry.view<const Zombie, const Transform>(entt::exclude<Corpse>).each()) check(entity, transform);
}

Situation Server::situationOf(const Client& client) {
    const Player& player = registry.get<Player>(client.player);
    const Task* task = registry.try_get<Task>(client.player);
    const bool asleep = isAsleep(registry, client.player), walking = player.speed > 0;
    Situation situation;
    situation.now[Situation::Running] = walking && player.running;
    situation.now[Situation::Heavy] = walking ? burden(registry, client.player) : 0;
    situation.now[Situation::Working] = tasksOf(client).isWorkingHard();
    situation.now[Situation::Busy] = task && !task->walking && !asleep;
    situation.now[Situation::Fighting] = registry.all_of<Attack>(client.player);
    situation.now[Situation::Danger] = isInDanger(registry, client.player);
    situation.now[Situation::Idle] = !task && !walking && !situation.now[Situation::Fighting];
    situation.now[Situation::Sleeping] = asleep;
    situation.now[Situation::Dark] = darkness(hourOf(days)) * (1 - lightAt(registry, registry.get<Transform>(client.player).position));
    return situation;
}

void Server::checkFall(Client& client) {
    const float harmless = 1.5f; // units
    const glm::vec3 feet = registry.get<Transform>(client.player).position;
    if (registry.all_of<Vault>(client.player) || isFalling(registry, client.player)) return;
    if (client.standing - feet.y > harmless && client.fallsOff >= 0)
        riskAccident(registry, client.player, typeOf(BuildingId(client.fallsOff)).fallAccidents);
    const Ground ground = groundUnder(registry, feet);
    client.standing = feet.y;
    client.fallsOff = ground.on == entt::null ? -1 : int(registry.get<Building>(ground.on).id);
}

bool Server::hit(Client& client) {
    Attack* attack = registry.try_get<Attack>(client.player);
    if (!attack || attack->landed || attack->time < attackLands * attack->seconds) return false;
    attack->landed = true;
    const Outcome outcome = landAttack(registry, client.player);
    changed |= outcome.worldChanged;
    if (!outcome.says.empty()) say(client, outcome.says);
    bool isHigher = false;
    for (const Outcome::Learned& learned : outcome.learned) isHigher |= gain(client, learned.skill, learned.experience);
    return isHigher;
}

bool Server::passBody(Client& client, float seconds) {
    if (registry.all_of<Unhurt>(client.player)) heal(registry, client.player);
    const Situation situation = situationOf(client);
    bool isDifferent = passHealth(registry, client.player, situation, seconds);
    changed |= wearClothes(registry, client.player, situation, seconds);
    isDifferent |= passTime(registry, client.player, situation, seconds);
    const Health& health = registry.get<Health>(client.player);
    if (!health.wounds.empty() || health.whole < mostHealth) client.newSkills = true; // it changes all the time
    if (health.hits > client.hits) { // it hurts, so he stops what he was doing
        tasksOf(client).stopAll();
        isDifferent = true;
    }
    client.hits = health.hits;
    if (health.whole <= 0) {
        tasksOf(client).stopAll();
        registry.remove<Vault, Attack>(client.player);
        Player& player = registry.get<Player>(client.player);
        player.dead = true;
        player.speed = 0;
        player.running = false;
        glm::vec3& place = registry.get<Transform>(client.player).position;
        place.y = groundUnder(registry, place).height;
        registry.get<Collider>(client.player).solid = false; // nobody bumps into someone who is only waiting
        const entt::entity body = leaveBody(registry, client.player);
        if (const std::string zombie = turnsInto(health); !zombie.empty()) registry.emplace<Rising>(body, findZombie(zombie));
        isDifferent = true;
    }
    if (isDifferent) applyCondition(registry, client.player);
    return isDifferent;
}

void Server::tick() {
    updateSquares();
    // A night takes long, so it goes by quickly when nobody is awake to notice.
    const float seconds = tickSeconds * (isEveryoneAsleep(registry) ? sleepSpeed : 1);
    days += seconds / (minutesPerDay * 60);
    bool newLevels = false;
    for (auto& [number, client] : clients) {
        client.messages = 0;
        client.silence += tickSeconds;
        // A tick's worth of time for each tick, and a bit more, so someone who is behind can catch up.
        client.allowed = std::min(client.allowed + 1.1f * tickSeconds, 0.25f);
        while (!client.waiting.empty() && client.waiting.front().command.seconds <= client.allowed) {
            const Numbered& next = client.waiting.front();
            glm::vec3 before = registry.get<Transform>(client.player).position;
            Command command = next.command;
            const Task* task = registry.try_get<Task>(client.player);
            if (command.automatic && !(task && task->walking)) command.walk = {0, 0}; // that Task was stopped or is done
            const Vault* vault = registry.try_get<Vault>(client.player);
            const std::optional<Vault> jump = vault ? std::optional(*vault) : std::nullopt;
            if (command.automatic && command.walk != glm::vec2(0)) openDoorAhead(client.player, command.walk);
            stepPlayer(registry, client.player, command);
            if (const Vault* begun = registry.try_get<Vault>(client.player); begun && !jump) changed |= jumpThroughGlass(registry, client.player, *begun);
            checkFall(client);
            newLevels |= hit(client);
            if (jump && !registry.all_of<Vault>(client.player)) riskJump(registry, client.player, *jump);
            // It is about how far he really got, so pushing against a wall doesn't count, and neither do jumps.
            if (!registry.all_of<Vault>(client.player))
                newLevels |= trainByWalking(client, command, glm::distance(before, registry.get<Transform>(client.player).position));
            if ((command.walk != glm::vec2(0) && !command.automatic) || command.vault || (command.attack && command.look)) tasksOf(client).stopAll();
            client.allowed -= next.command.seconds;
            client.time += next.command.seconds;
            client.lastDone = next.number;
            client.waiting.pop_front();
        }
        // Time stands still for who is dead or still chooses his profession.
        if (registry.get<Player>(client.player).dead || !registry.get<Profession>(client.player).id) continue;
        tasksOf(client).update();
        tellNews(client);
        if (passBody(client, seconds)) client.newSkills = newLevels = changed = true; // it also changes how much he can carry
    }
    changed |= moveFallingTrees(registry); // it can hurt someone. The next tick notices that
    changed |= moveZombies(registry); // the same
    changed |= riseBodies(registry, tickSeconds);
    changed |= growPlants(registry, seconds);
    switchLamps(registry, hourOf(days));
    changed |= burnLamps(registry, seconds);
    if (changed) sendWorld();
    // Twice per second is enough for a bar that fills up. But a new level can change his speed, and his own game has to know that at once.
    if (++ticks % 10 == 0 || newLevels) sendSkills();
    sendMoves();
}

bool Server::gain(Client& client, SkillId skill, float experience) {
    if (experience <= 0) return false;
    client.newSkills = true;
    const bool isHigher = gainExperience(registry, client.player, skill, experience);
    changed |= isHigher; // his limits can be higher now
    return isHigher;
}

// Experience for each unit that he walked.
bool Server::trainByWalking(Client& client, const Command& command, float walked) {
    const float load = burden(registry, client.player);
    bool isHigher = load > 0 && gain(client, strengthSkill(), (1 + load) * walked); // up to two with the most he can carry
    if (registry.get<Player>(client.player).running) {
        isHigher |= gain(client, runningSkill(), 0.3f * walked);
        isHigher |= gain(client, fitnessSkill(), 0.3f * walked);
    } else { // who runs doesn't notice much
        isHigher |= gain(client, perceptionSkill(), (command.look ? 1.0f : 0.3f) * walked);
        if (command.look) isHigher |= gain(client, nimbleSkill(), walked);
    }
    return isHigher;
}

void Server::sendSkills() {
    for (auto& [number, client] : clients) {
        if (!client.newSkills) continue;
        client.newSkills = false;
        Message message(MessageKind::Skills);
        const std::optional<ProfessionId> profession = registry.get<Profession>(client.player).id;
        message.put(profession ? int(*profession) : -1);
        for (const Skills::Skill& skill : registry.get<Skills>(client.player).list) {
            message.put(skill.level);
            message.put(skill.experience);
        }
        const std::set<std::string>& known = registry.get<Known>(client.player).ids;
        message.put(int(known.size()));
        for (const std::string& id : known) message.putText(id);
        const Condition& condition = registry.get<Condition>(client.player);
        for (float need : condition.needs) message.put(need);
        for (int level : condition.levels) message.put(level);
        const Health& health = registry.get<Health>(client.player);
        message.put(health.whole);
        message.put(health.lived);
        message.put(health.hits);
        for (float left : health.left) message.put(left);
        for (const Health::Cover& cover : health.covers) message.put(cover);
        message.put(int(health.wounds.size()));
        for (const Wound& wound : health.wounds) message.put(wound);
        letters.push_back({number, message, true});
    }
}

void Server::sendWorld() {
    writer.update(registry);
    for (auto& [number, client] : clients) {
        Message message(MessageKind::World);
        message.put(client.player); // which one is you
        writer.write(message, registry, client.player, client.squares, client.known);
        letters.push_back({number, message, true});
    }
    changed = false;
}

void Server::sendMoves() {
    for (const auto& [number, receiver] : clients) {
        Message message(MessageKind::Moves);
        message.put(days);
        for (const auto& [other, client] : clients) {
            if (!receiver.known.contains(client.player)) continue; // too far away
            message.put(true); // here comes another one
            message.put(client.player);
            message.put(client.lastDone);
            message.put(client.time);
            message.put(stateOf(registry, client.player));
            const Task* task = registry.try_get<Task>(client.player);
            Task shown = task ? *task : Task{};
            shown.waiting = tasksOf(client).waiting();
            message.put(shown);
        }
        message.put(false);
        for (auto [entity, zombie, transform] : registry.view<Zombie, Transform>(entt::exclude<Corpse>).each()) {
            if (!receiver.known.contains(entity)) continue;
            message.put(true);
            message.put(entity);
            message.put(stateOf(zombie, transform));
        }
        message.put(false);
        letters.push_back({number, message, false});
    }
}

std::vector<Server::Letter> Server::takeLetters() { return std::exchange(letters, {}); }
