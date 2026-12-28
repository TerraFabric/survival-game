#include "accidents.h"
#include "shared/building.h"
#include <engine/scene/components.h>
#include <random>

static float dice(float most) {
    static std::mt19937 random(std::random_device{}());
    return std::uniform_real_distribution<float>(0, most)(random);
}

void riskAccident(entt::registry& registry, entt::entity player, const std::vector<Accident>& accidents, std::optional<SkillId> skill) {
    float risk = 1 / partLeft(registry, player, Effect::Working);
    if (skill) risk *= 1 - 0.8f * float(registry.get<Skills>(player)[*skill].level) / maxLevel; // a fifth is left at the highest level
    for (const Accident& accident : accidents)
        if (dice(1) < accident.chance * risk)
            addWound(registry, player, accident.wound, accident.parts[size_t(dice(float(accident.parts.size()))) % accident.parts.size()]);
}

void riskJump(entt::registry& registry, entt::entity player, const Vault& jump) {
    const glm::vec3 middle = (jump.from + jump.to) / 2.0f;
    const BuildingType* over = nullptr;
    float closest = 3; // units. A fence is long, and he can jump over its end
    for (auto [entity, building, transform] : registry.view<Building, Vaultable, Transform>().each())
        if (const float distance = glm::distance(transform.position, middle); distance < closest) {
            closest = distance;
            over = &typeOf(building.id);
        }
    if (over) riskAccident(registry, player, over->jumpAccidents);
}
