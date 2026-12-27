#pragma once
#include "shared/components.h"
#include "shared/health.h"

// What goes wrong by chance. Only the server throws the dice.

// More likely for someone who is tired, hurt or drunk, and less with a high level in the skill, if there is one.
void riskAccident(entt::registry& registry, entt::entity player, const std::vector<Accident>& accidents, std::optional<SkillId> skill = {});
void riskJump(entt::registry& registry, entt::entity player, const Vault& jump); // when he lands behind something
