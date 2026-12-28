#pragma once
#include "work.h"

// Keeping tools in order: sharpening blades and repairing. How they wear out is in items.h, see Durability.

extern const std::string sharpeningBlades; // the use of an item, such as a stone

// Why he can't do it with this item, or an empty text if he can.
std::string sharpenProblem(const entt::registry& registry, entt::entity player, const std::vector<entt::entity>& usable, entt::entity item);
std::string repairProblem(const entt::registry& registry, entt::entity player, const std::vector<entt::entity>& usable, entt::entity item);

std::vector<Work::Part> repairMaterials(const ItemType& type); // none if it can't be repaired
int repairGain(const entt::registry& registry, entt::entity item); // how many uses the next repair gives back. Less each time

void sharpen(entt::registry& registry, entt::entity blade); // as far as its condition allows
void repair(entt::registry& registry, entt::entity player, entt::entity tool); // uses up the materials. Ask repairProblem first
