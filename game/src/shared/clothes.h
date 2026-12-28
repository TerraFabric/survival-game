#pragma once
#include "items.h"

// What clothes do for the body below them: they stop some wounds, and get dirty and bloody. Dirty ones get open wounds infected sooner.
// What each one covers and stops is in assets/data/items.json, see Garment in health.h.

// On every piece of clothing, also when nobody wears it. Both go from 0, clean, to 1.
struct Clothing {
    float dirt = 0, blood = 0;
};

float protection(const entt::registry& registry, entt::entity player, WoundId wound, PartId part); // the chance that his clothes stop it, from 0 to 1
float filthOver(const entt::registry& registry, entt::entity player, PartId part); // of the dirtiest piece that covers it, from 0 to 1
Clothing worstClothing(const entt::registry& registry, entt::entity player); // the most dirt and the most blood on something he wears. That makes him sick
std::vector<std::string> clothingTexts(const entt::registry& registry, entt::entity item); // for the interface. None for what is no clothing

// These return true when a piece looks different than before, because then everyone has to hear about it.
bool wearClothes(entt::registry& registry, entt::entity player, const Situation& situation, float seconds); // they get dirty, and bloody where he bleeds
bool addBlood(entt::registry& registry, entt::entity item, float amount);

// --- Washing, at a building that has "washes"

entt::entity washingPlace(const entt::registry& registry, entt::entity player); // the closest one, or null
std::string washProblem(const entt::registry& registry, entt::entity player, entt::entity item); // empty if he can
void wash(entt::registry& registry, entt::entity item);
