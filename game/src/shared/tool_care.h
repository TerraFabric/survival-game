#pragma once
#include "building.h"
#include "work.h"

// Keeping tools in order: how they wear out, sharpening blades and repairing. How worn one is, is in items.h, see Durability.
// Chance is up to the server. Here are only the numbers for it, so the interface can show them.

// Something that sharpens: an item, or a building to stand at.
struct SharpeningWay {
    Sharpening how;
    std::string name;
    std::optional<ItemId> item{};
    std::optional<BuildingId> building{};
};
std::vector<SharpeningWay> sharpeningWays(); // always in the same order. A Task has the place in this list
entt::entity closestOf(const entt::registry& registry, entt::entity player, BuildingId id); // null if there is none

// Why he can't do it with this item, or an empty text if he can. Way: a place in the "repair" of its type.
std::string sharpenProblem(const entt::registry& registry, entt::entity player, const std::vector<entt::entity>& usable, entt::entity blade, const SharpeningWay& way);
std::string repairProblem(const entt::registry& registry, entt::entity player, const std::vector<entt::entity>& usable, entt::entity tool, int way);

Work::Part repairMaterial(const ItemType& type, int way); // what it uses up
int repairGain(const entt::registry& registry, entt::entity player, entt::entity tool, int way); // how many uses it gives back. Less each time
float repairRisk(const entt::registry& registry, entt::entity player, entt::entity tool, int way); // from 0 to 1, that it fails
float slipRisk(const entt::registry& registry, entt::entity player, const Sharpening& how);        // the same, that he slips and damages the blade
float wearRisk(const entt::registry& registry, entt::entity player);                               // that using a tool once wears it out

float sharpen(entt::registry& registry, entt::entity blade); // as far as its condition allows. Returns how much sharper it got, up to 1
void slip(entt::registry& registry, entt::entity blade);
void repair(entt::registry& registry, entt::entity player, entt::entity tool, int way, bool works); // uses up the material either way

// Uses it once, which also makes it blunt. A blunt blade wears out faster. If the handle breaks, he keeps the head.
// Returns what to tell him if it broke, and then the tool is gone. Does nothing to what never breaks.
std::string wearOut(entt::registry& registry, entt::entity player, entt::entity tool);
