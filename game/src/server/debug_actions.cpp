#include "debug_actions.h"
#include "zombies.h"
#include "shared/building.h"
#include "shared/combat.h"
#include "shared/components.h"
#include "shared/crafting.h"
#include "shared/health.h"
#include "shared/items.h"
#include "shared/knowledge.h"
#include "shared/movement.h"
#include "shared/needs.h"
#include "shared/professions.h"
#include "shared/skills.h"
#include "shared/storeys.h"
#include "shared/zombies.h"
#include <cmath>
#include <engine/scene/components.h>
#include <vector>

void heal(entt::registry& registry, entt::entity player) {
    Health& health = registry.get<Health>(player);
    Health healthy;
    healthy.lived = health.lived;
    healthy.hits = health.hits; // or it would look like he got hurt again
    health = healthy;
}

// The next tick notices when he is dead. Until then he gets a bit better, so at exactly 0 he would live on.
static void damage(Health& health, float amount) {
    health.whole -= amount;
    if (health.whole <= 0) health.whole = -1;
}

bool isValid(const DebugAction& action) {
    auto isIn = [&](int count) { return action.what >= 0 && action.what < count; };
    auto isInOrAll = [&](int count) { return action.what == DebugAction::all || isIn(count); };
    if (!std::isfinite(action.amount)) return false;
    for (int axis = 0; axis < 3; ++axis)
        if (!std::isfinite(action.position[axis])) return false;
    switch (action.kind) {
    case DebugAction::GiveItem: return isIn(itemTypeCount()) && action.amount >= 1 && action.amount <= DebugAction::mostItems;
    case DebugAction::ChangeProfession: return isIn(professionCount());
    case DebugAction::SetSkill: return isInOrAll(skillCount()) && action.amount >= 0 && action.amount <= maxLevel;
    case DebugAction::SetNeed: return isInOrAll(needCount()) && action.amount >= 0 && action.amount <= mostNeed;
    case DebugAction::Hurt: return isIn(woundTypeCount()) && action.part >= 0 && action.part < partCount();
    case DebugAction::SetSickness: return isIn(sicknessCount()) && action.amount >= 0 && action.amount <= 1;
    case DebugAction::AddZombie: return isIn(zombieTypeCount());
    case DebugAction::SetHour: return action.amount >= 0 && action.amount < 24;
    default: return action.kind >= 0 && action.kind < DebugAction::count;
    }
}

static void changeProfession(entt::registry& registry, entt::entity player, ProfessionId id) {
    Skills skills; // all at 0
    for (const ProfessionType::Start& start : typeOf(id).skills) skills.list[int(start.skill)].level = start.level;
    registry.replace<Profession>(player, id);
    registry.replace<Skills>(player, skills);
}

static void learnAll(entt::registry& registry, entt::entity player) {
    std::set<std::string>& known = registry.get<Known>(player).ids;
    for (const Recipe& recipe : allRecipes()) known.insert(recipe.id);
    for (int i = 0; i < buildingTypeCount(); ++i) known.insert(typeOf(BuildingId(i)).id);
}

static void killZombies(entt::registry& registry, entt::entity player) {
    std::vector<entt::entity> living; // first a list, because dying changes what we go over
    for (auto [entity, zombie] : registry.view<Zombie>(entt::exclude<Corpse>).each()) living.push_back(entity);
    for (entt::entity zombie : living) hurtZombie(registry, zombie, player, registry.get<Zombie>(zombie).health, 0);
}

static void finishBlueprints(entt::registry& registry) {
    std::vector<entt::entity> ready;
    for (auto [entity, blueprint] : registry.view<Blueprint>().each())
        if (!isSomeoneInside(registry, entity)) ready.push_back(entity);
    for (entt::entity blueprint : ready) finish(registry, blueprint);
}

// On the ground or floor there.
static glm::vec3 footingAt(const entt::registry& registry, glm::vec3 position) {
    position = clampToMap(position);
    position.y = groundUnder(registry, position).height;
    return position;
}

template <typename Mark>
static void mark(entt::registry& registry, entt::entity player, bool on) {
    if (on) registry.emplace_or_replace<Mark>(player);
    else registry.remove<Mark>(player);
}

void carryOut(entt::registry& registry, entt::entity player, const DebugAction& action) {
    switch (action.kind) {
    case DebugAction::GiveItem:
        for (entt::entity item : addItems(registry, ItemId(action.what), int(action.amount))) store(registry, player, item);
        break;
    case DebugAction::ChangeProfession: changeProfession(registry, player, ProfessionId(action.what)); break;
    case DebugAction::SetSkill:
        for (int i = 0; i < skillCount(); ++i)
            if (action.what == DebugAction::all || action.what == i) registry.get<Skills>(player).list[i] = {int(action.amount), 0};
        break;
    case DebugAction::LearnAll: learnAll(registry, player); break;
    case DebugAction::ForgetAll: registry.get<Known>(player).ids.clear(); break;
    case DebugAction::SetNeed:
        for (int i = 0; i < needCount(); ++i) // its level follows in the next tick, and so does what measures his health
            if (action.what == DebugAction::all || action.what == i) registry.get<Condition>(player).needs[i] = action.amount;
        break;
    case DebugAction::Heal: heal(registry, player); break;
    case DebugAction::Damage: damage(registry.get<Health>(player), action.amount); break;
    case DebugAction::Hurt: addWound(registry, player, WoundId(action.what), PartId(action.part)); break;
    case DebugAction::SetSickness: registry.get<Health>(player).sicknesses[action.what] = action.amount; break;
    case DebugAction::SetUnhurt: mark<Unhurt>(registry, player, action.amount > 0); break;
    case DebugAction::SetUnseen: mark<Unseen>(registry, player, action.amount > 0); break;
    case DebugAction::GoTo:
        registry.remove<Vault, Attack>(player);
        registry.get<Transform>(player).position = footingAt(registry, action.position);
        break;
    case DebugAction::AddZombie: addZombie(registry, ZombieId(action.what), {footingAt(registry, action.position)}); break;
    case DebugAction::KillZombies: killZombies(registry, player); break;
    case DebugAction::FinishBlueprints: finishBlueprints(registry); break;
    default: break;
    }
    applyStrength(registry, player);
    applyCondition(registry, player);
    learnFromSkills(registry, player); // what everyone knows, and what his levels teach
}
