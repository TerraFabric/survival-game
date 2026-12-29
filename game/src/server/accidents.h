#pragma once
#include "shared/components.h"
#include "shared/health.h"

// What goes wrong by chance. Only the server throws the dice.

bool happens(float chance); // from 0, never, to 1, always
float randomBetween(float least, float most);

// More likely for someone who is tired, hurt or drunk, and less with a high level in the skill, if there is one.
void riskAccident(entt::registry& registry, entt::entity player, const std::vector<Accident>& accidents, std::optional<SkillId> skill = {});
entt::entity jumpedOver(const entt::registry& registry, const Vault& jump); // the building that he jumps over, or null
void riskJump(entt::registry& registry, entt::entity player, const Vault& jump); // when he lands behind it
