#include "zombies.h"
#include "accidents.h"
#include "combat.h"
#include "debug_actions.h"
#include "shared/building.h"
#include "shared/clothes.h"
#include "shared/components.h"
#include "shared/items.h"
#include "shared/movement.h"
#include "shared/path.h"
#include "shared/professions.h"
#include "shared/squares.h"
#include "shared/vault.h"
#include <algorithm>
#include <engine/physics/collider.h>
#include <engine/physics/near.h>
#include <glm/gtc/constants.hpp>
#include <utility>

static const float radius = 0.3f; // of its body, in units

// On each one that lives, only on the server.
struct ZombieMind {
    entt::entity prey = entt::null; // the player it is after
    glm::vec3 lastSeen{0};          // where he was
    float sinceSeen = 0;            // seconds
    float untilLook = 0;            // it looks around only a few times per second
    float untilPath = 0;            // and looks for a way only now and then, because that takes long
    std::vector<glm::vec3> path;    // around what is in the way. Empty when it can walk straight there
    entt::entity knocksOn = entt::null; // the door or window that is in its way
    Vault climb;                    // through a window, while it does that
    float untilStroll = 3;          // when nobody is there, it walks a bit now and then
    glm::vec3 strollTo{0};
    bool strolls = false;
};

static void setDoing(Zombie& zombie, Zombie::Doing doing) {
    if (zombie.doing != doing) zombie.time = 0;
    zombie.doing = doing;
}

static float farOnGround(glm::vec3 a, glm::vec3 b) { return glm::length(glm::vec2(a.x - b.x, a.z - b.z)); }
static glm::vec3 facing(const Transform& transform) { return {glm::sin(transform.angles.y), 0, glm::cos(transform.angles.y)}; }

entt::entity addZombie(entt::registry& registry, ZombieId id, const Transform& place) {
    std::vector<entt::entity> clothes;
    for (const std::string& item : typeOf(id).wears) {
        clothes.push_back(addItem(registry, findItem(item), 1));
        if (Clothing* clothing = registry.try_get<Clothing>(clothes.back())) *clothing = {randomBetween(0.6f, 1), randomBetween(0.4f, 1)};
    }
    Appearance look;
    for (int trait = 0; trait < Appearance::count; ++trait) {
        const int most = int(choicesOf(Appearance::Trait(trait)).size());
        look.choice[trait] = std::min(int(randomBetween(0, float(most))), most - 1);
    }
    return addZombie(registry, id, place, look, clothes);
}

entt::entity addZombie(entt::registry& registry, ZombieId id, const Transform& place, const Appearance& look, const std::vector<entt::entity>& items) {
    const entt::entity zombie = registry.create();
    registry.emplace<Appearance>(zombie, look);
    registry.emplace<Belongings>(zombie, items);
    registry.emplace<Zombie>(zombie, Zombie{.id = id, .health = typeOf(id).health});
    registry.emplace<ZombieMind>(zombie);
    registry.emplace<Transform>(zombie, place);
    registry.emplace<Collider>(zombie, Collider{.radius = radius, .moves = true});
    return zombie;
}

static void becomeBody(entt::registry& registry, entt::entity zombie, const std::vector<entt::entity>& items) {
    const float mostWeight = 50; // kg, the same as for the body of a player
    registry.emplace<Corpse>(zombie);
    registry.emplace<Container>(zombie, typeOf(registry.get<Zombie>(zombie).id).name + " (dead)", mostWeight, Size::Bulky, false, items);
}

void addDeadZombie(entt::registry& registry, ZombieId id, const Transform& place, const Appearance& look, const std::vector<entt::entity>& items) {
    const entt::entity zombie = registry.create();
    registry.emplace<Appearance>(zombie, look);
    registry.emplace<Zombie>(zombie, Zombie{.id = id});
    registry.emplace<Transform>(zombie, place);
    becomeBody(registry, zombie, items);
}

bool riseBodies(entt::registry& registry, float seconds) {
    std::vector<entt::entity> ready;
    for (auto [entity, rising] : registry.view<Rising>().each())
        if ((rising.left -= seconds) <= 0) ready.push_back(entity);
    for (entt::entity body : ready) {
        // A new thing in the world, with what nobody took in the meantime.
        const Transform place = registry.get<Transform>(body);
        const Appearance look = registry.get<Appearance>(body);
        const std::vector<entt::entity> items = registry.get<Container>(body).items;
        const entt::entity zombie = addZombie(registry, registry.get<Rising>(body).id, place, look, items);
        registry.get<Zombie>(zombie).doing = Zombie::Rise;
        registry.destroy(body);
    }
    return !ready.empty();
}

ZombieState stateOf(const Zombie& zombie, const Transform& transform) {
    return {transform.position, transform.angles.y, zombie.hits, zombie.doing, zombie.time, zombie.speed};
}

// --- What it notices

// Not who is dead, still chooses his profession, or hides with the debug window.
static bool isPrey(const entt::registry& registry, entt::entity player) {
    return registry.valid(player) && registry.all_of<Player, Transform>(player) && !registry.get<Player>(player).dead && registry.get<Profession>(player).id && !registry.all_of<Unseen>(player);
}

static bool canSee(const entt::registry& registry, entt::entity entity, entt::entity player, bool isAfterHim) {
    const float close = 3; // units. It notices who is this close, also behind its back
    const Transform& own = registry.get<Transform>(entity);
    const glm::vec3 there = registry.get<Transform>(player).position;
    const float far = farOnGround(own.position, there);
    if (far > typeOf(registry.get<Zombie>(entity).id).sees || glm::abs(there.y - own.position.y) > 1.5f) return false;
    const bool inFront = glm::dot(there - own.position, facing(own)) > 0.2f * far; // about 80 degrees to each side
    return (far < close || isAfterHim || inFront) && !isSomethingBetween(registry, own.position, there, true);
}

static void look(const entt::registry& registry, entt::entity entity, ZombieMind& mind) {
    const float forgets = registry.valid(mind.knocksOn) ? 60.0f : 10.0f; // seconds after it last saw him
    const float follows = 2; // for this long it still guesses where he went, such as behind a door
    if (!isPrey(registry, mind.prey) || mind.sinceSeen > forgets) mind.prey = entt::null;
    if (mind.prey != entt::null && mind.sinceSeen < follows) mind.lastSeen = registry.get<Transform>(mind.prey).position;
    entt::entity seen = entt::null;
    float closest = 1000;
    for (auto [player, component, transform] : registry.view<const Player, const Transform>().each()) {
        const float far = farOnGround(transform.position, registry.get<Transform>(entity).position);
        if (far >= closest || !isPrey(registry, player) || !canSee(registry, entity, player, player == mind.prey)) continue;
        closest = far;
        seen = player;
    }
    if (seen == entt::null) return;
    mind.prey = seen;
    mind.lastSeen = registry.get<Transform>(seen).position;
    mind.sinceSeen = 0;
}

bool isInDanger(const entt::registry& registry, entt::entity player) {
    const float close = 8; // units
    for (auto [entity, mind, transform] : registry.view<const ZombieMind, const Transform>().each())
        if (mind.prey == player && mind.sinceSeen < 1 && glm::distance(transform.position, registry.get<Transform>(player).position) < close) return true;
    return false;
}

// --- What it does

static void turnTo(Transform& transform, glm::vec3 place, float turning) { // radians per second
    const glm::vec3 way = place - transform.position;
    if (glm::length(glm::vec2(way.x, way.z)) < 0.01f) return;
    const float half = glm::pi<float>();
    const float left = glm::mod(glm::atan(way.x, way.z) - transform.angles.y + half, 2 * half) - half; // the short way around
    transform.angles.y += glm::clamp(left, -turning * tickSeconds, turning * tickSeconds);
}

// Walks where it faces, so it makes a curve when it has to turn.
static void walkTo(entt::registry& registry, entt::entity entity, Zombie& zombie, glm::vec3 place, float speed) {
    Transform& transform = registry.get<Transform>(entity);
    turnTo(transform, place, 3);
    const glm::vec3 way = place - transform.position, front = facing(transform);
    const float ahead = glm::dot(way, front) / glm::max(farOnGround(place, transform.position), 0.01f);
    zombie.speed = isFalling(registry, entity) ? 0 : speed * glm::clamp(ahead, 0.0f, 1.0f); // it turns first when the place is behind it
    setDoing(zombie, zombie.speed > 0 ? Zombie::Walk : Zombie::Stand);
    transform.position += front * zombie.speed * tickSeconds;
}

// What it gets to very soon on its way: a closed door or whole glass, or else a wall with an opening to climb through. Or null.
static entt::entity obstacleAhead(const entt::registry& registry, glm::vec3 feet, const ZombieMind& mind, glm::vec3 goal) {
    const float reach = 0.6f, step = 0.1f; // units
    glm::vec3 place = feet;
    size_t next = 0;
    for (float far = 0; far < reach; far += step) {
        glm::vec3 to = next < mind.path.size() ? mind.path[next] : goal;
        if (farOnGround(place, to) < step && ++next <= mind.path.size()) to = next < mind.path.size() ? mind.path[next] : goal;
        const float left = farOnGround(place, to);
        if (left > 0.01f) place += glm::min(step / left, 1.0f) * glm::vec3(to.x - place.x, 0, to.z - place.z);
        if (const entt::entity closed = closedAt(registry, place); closed != entt::null) return closed;
        for (entt::entity entity : thingsNear(registry, place, 0)) {
            const Building* wall = registry.try_get<Building>(entity);
            if (!wall || !registry.all_of<Vaultable>(entity) || typeOf(wall->id).opening.empty()) continue;
            const Transform& there = registry.get<Transform>(entity);
            const float half = 0.5f; // units from the middle of the opening. Next to it is only wall
            if (glm::abs(there.position.y - feet.y) < 1 && farOnGround(there.position, place) < half && distanceTo(place, there, registry.get<Collider>(entity)) <= 0) return entity;
        }
    }
    return entt::null;
}

static void startClimb(entt::registry& registry, entt::entity entity, Zombie& zombie, ZombieMind& mind, entt::entity wall) {
    const Transform& there = registry.get<Transform>(wall);
    const glm::vec3 feet = registry.get<Transform>(entity).position;
    glm::vec3 across(glm::sin(there.angles.y), 0, glm::cos(there.angles.y));
    if (glm::dot(feet - there.position, across) > 0) across = -across; // to the other side
    glm::vec3 to = there.position + across * (registry.get<Collider>(wall).halfSize.y + radius + 0.1f);
    to.y = feet.y;
    if (!isFree(registry, entity, to)) return setDoing(zombie, Zombie::Stand); // it waits until there is room
    mind.climb = {feet, to, 0, true};
    setDoing(zombie, Zombie::Climb);
}

static void climb(entt::registry& registry, entt::entity entity, Zombie& zombie, ZombieMind& mind) {
    Transform& transform = registry.get<Transform>(entity);
    mind.climb.time = zombie.time / climbSeconds * secondsOf(mind.climb);
    turnTo(transform, mind.climb.to, 6);
    transform.position = placeIn(mind.climb);
    if (zombie.time < climbSeconds) return;
    mind.untilPath = 0; // from here it can be another way
    setDoing(zombie, Zombie::Stand);
}

// True if the players have to know: it broke, or it begins to look weak.
static bool knock(entt::registry& registry, ZombieMind& mind) {
    Strength& strength = registry.get<Strength>(mind.knocksOn);
    const bool wasWeak = isWeak(registry, mind.knocksOn);
    if (--strength.left > 0) return isWeak(registry, mind.knocksOn) != wasWeak;
    if (Glass* glass = registry.try_get<Glass>(mind.knocksOn)) glass->broken = true;
    else registry.destroy(mind.knocksOn); // nothing is left of a door
    mind.knocksOn = entt::null;
    mind.untilPath = 0;
    mind.sinceSeen = glm::min(mind.sinceSeen, 3.0f); // now it wants to look inside
    return true;
}

// Straight to the prey, or around what is in the way. It knocks on closed doors and windows until they break, and climbs through windows.
static void follow(entt::registry& registry, entt::entity entity, Zombie& zombie, ZombieMind& mind) {
    const glm::vec3 feet = registry.get<Transform>(entity).position;
    const float there = 0.3f; // units. This close it has reached a place
    const bool seesHim = mind.sinceSeen < 0.5f;
    const glm::vec3 goal = seesHim ? registry.get<Transform>(mind.prey).position : mind.lastSeen;
    mind.untilPath -= tickSeconds;
    if (mind.untilPath <= 0) {
        mind.untilPath = 1;
        mind.path.clear();
        // What is lower than a wall is no problem for its eyes, but it is for its feet.
        bool straight = glm::abs(goal.y - feet.y) < 0.5f;
        const float far = farOnGround(feet, goal);
        for (float along = 0.3f; along < far && straight; along += 0.3f) straight = isFree(registry, entity, glm::mix(feet, goal, along / far));
        if (!straight)
            if (std::optional<std::vector<glm::vec3>> path = findPath(registry, entity, goal, true)) mind.path = std::move(*path);
    }
    while (!mind.path.empty() && farOnGround(feet, mind.path.front()) <= there) mind.path.erase(mind.path.begin());
    const entt::entity obstacle = obstacleAhead(registry, feet, mind, goal);
    const bool isClosed = obstacle != entt::null && registry.any_of<Door, Glass>(obstacle);
    mind.knocksOn = isClosed && registry.all_of<Strength>(obstacle) ? obstacle : entt::entity(entt::null);
    if (mind.knocksOn != entt::null) return setDoing(zombie, Zombie::Attack);
    if (obstacle != entt::null && !isClosed) return startClimb(registry, entity, zombie, mind, obstacle);
    const glm::vec3 next = mind.path.empty() ? goal : mind.path.front();
    if (farOnGround(feet, next) > there) walkTo(registry, entity, zombie, next, typeOf(zombie.id).speed);
    else setDoing(zombie, Zombie::Stand); // he was here
}

static void stroll(entt::registry& registry, entt::entity entity, Zombie& zombie, ZombieMind& mind) {
    const glm::vec3 feet = registry.get<Transform>(entity).position;
    mind.untilStroll -= tickSeconds;
    if (mind.untilStroll <= 0) { // now it changes what it does
        mind.strolls = !mind.strolls;
        mind.untilStroll = randomBetween(4, 10);
        const float angle = randomBetween(0, glm::two_pi<float>());
        mind.strollTo = clampToMap(feet + randomBetween(1, 4) * glm::vec3(glm::sin(angle), 0, glm::cos(angle)));
    }
    if (mind.strolls && farOnGround(feet, mind.strollTo) > 0.3f) walkTo(registry, entity, zombie, mind.strollTo, 0.5f * typeOf(zombie.id).speed);
    else setDoing(zombie, Zombie::Stand);
}

static bool canGrab(const entt::registry& registry, entt::entity entity, entt::entity player, float reach) {
    const glm::vec3 own = registry.get<Transform>(entity).position, there = registry.get<Transform>(player).position;
    return farOnGround(own, there) < reach && glm::abs(own.y - there.y) < 1 && !isSomethingBetween(registry, own, there);
}

// True if the players have to know what it did to a door or window.
static bool attack(entt::registry& registry, entt::entity entity, Zombie& zombie, ZombieMind& mind) {
    const float further = 0.2f; // units. A small step back is not enough to get away
    const ZombieType& type = typeOf(zombie.id);
    const float lands = zombieAttackLands * type.seconds;
    Transform& transform = registry.get<Transform>(entity);
    const bool knocks = registry.valid(mind.knocksOn), hasPrey = !knocks && isPrey(registry, mind.prey);
    bool changed = false;
    if (knocks && zombie.time < lands) turnTo(transform, registry.get<Transform>(mind.knocksOn).position, 3);
    if (hasPrey && zombie.time < lands) turnTo(transform, registry.get<Transform>(mind.prey).position, 1.5f);
    const bool landsNow = zombie.time < lands && zombie.time + tickSeconds >= lands;
    if (landsNow && knocks && !isOpen(registry, mind.knocksOn) && registry.all_of<Strength>(mind.knocksOn)) changed = knock(registry, mind);
    if (landsNow && hasPrey && canGrab(registry, entity, mind.prey, type.reach + further)) {
        const glm::vec3 way = registry.get<Transform>(mind.prey).position - transform.position;
        if (glm::dot(way, facing(transform)) > 0) riskAccident(registry, mind.prey, type.attack);
    }
    if (zombie.time + tickSeconds >= type.seconds) setDoing(zombie, Zombie::Stand);
    return changed;
}

bool moveZombies(entt::registry& registry) {
    bool changed = false;
    for (auto [entity, zombie, mind, transform] : registry.view<Zombie, ZombieMind, Transform>().each()) {
        if (!isAllLoadedAround(registry, transform.position)) continue; // it waits, or it would walk through walls that aren't there yet
        zombie.speed = 0;
        zombie.time += tickSeconds;
        mind.sinceSeen += tickSeconds;
        mind.untilLook -= tickSeconds;
        if (mind.untilLook <= 0) {
            mind.untilLook = 0.25f;
            look(registry, entity, mind);
        }
        if (zombie.doing == Zombie::Stagger && zombie.time < staggerSeconds) continue;
        if (zombie.doing == Zombie::Rise && zombie.time < riseSeconds) continue;
        if (zombie.doing == Zombie::Climb) {
            climb(registry, entity, zombie, mind);
            continue; // nothing is in its way there
        }
        if (zombie.doing == Zombie::Attack) changed |= attack(registry, entity, zombie, mind);
        else if (!isPrey(registry, mind.prey)) stroll(registry, entity, zombie, mind);
        else if (canGrab(registry, entity, mind.prey, typeOf(zombie.id).reach)) {
            mind.knocksOn = entt::null;
            setDoing(zombie, Zombie::Attack);
        } else follow(registry, entity, zombie, mind);
        collide(registry, entity);
        keepOnMap(registry, entity);
        findFooting(registry, entity, tickSeconds);
    }
    return changed;
}

bool hurtZombie(entt::registry& registry, entt::entity entity, entt::entity player, float damage, float push) {
    Zombie& zombie = registry.get<Zombie>(entity);
    Transform& transform = registry.get<Transform>(entity);
    const glm::vec3 from = registry.get<Transform>(player).position;
    glm::vec3 away = transform.position - from;
    away.y = 0;
    away = glm::length(away) > 0.01f ? glm::normalize(away) : facing(registry.get<Transform>(player));
    ++zombie.hits;
    zombie.health -= damage;
    zombie.doing = Zombie::Stagger;
    zombie.time = 0;
    zombie.speed = 0;
    transform.angles.y = glm::atan(-away.x, -away.z); // to who hit it, because it falls over on its back
    for (int i = 0; i < 4; ++i) { // in small steps, or it could end up behind a wall
        transform.position += away * push / 4.0f;
        collide(registry, entity);
    }
    keepOnMap(registry, entity);
    if (zombie.health > 0) {
        ZombieMind& mind = registry.get<ZombieMind>(entity);
        mind.prey = player;
        mind.lastSeen = from;
        mind.sinceSeen = 0;
        return false;
    }
    findFooting(registry, entity, 10); // all the way down
    registry.remove<ZombieMind, Collider>(entity);
    const std::vector<entt::entity> items = registry.get<Belongings>(entity).items;
    registry.remove<Belongings>(entity);
    becomeBody(registry, entity, items);
    return true;
}
