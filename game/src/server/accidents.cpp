#include "accidents.h"
#include "shared/building.h"
#include "shared/clothes.h"
#include <engine/scene/components.h>
#include <random>

static float dice(float most) {
    static std::mt19937 random(std::random_device{}());
    return std::uniform_real_distribution<float>(0, most)(random);
}

bool happens(float chance) { return dice(1) < chance; }
float randomBetween(float least, float most) { return least + dice(most - least); }

void riskAccident(entt::registry& registry, entt::entity player, const std::vector<Accident>& accidents, std::optional<SkillId> skill) {
    float risk = 1 / partLeft(registry, player, Effect::Working);
    if (skill) risk *= withSkill(registry, player, *skill, 0.2f);
    for (const Accident& accident : accidents) {
        if (!happens(accident.chance * risk)) continue;
        const PartId part = accident.parts[size_t(dice(float(accident.parts.size()))) % accident.parts.size()];
        if (happens(protection(registry, player, accident.wound, part))) continue; // his clothes stopped it
        addWound(registry, player, accident.wound, part);
        if (const std::optional<SicknessId> sickness = typeOf(accident.wound).sickens) catchSickness(registry, player, *sickness);
    }
}

entt::entity jumpedOver(const entt::registry& registry, const Vault& jump) {
    const glm::vec3 middle = (jump.from + jump.to) / 2.0f;
    entt::entity over = entt::null;
    float closest = 3; // units. A fence is long, and he can jump over its end
    for (auto [entity, building, transform] : registry.view<const Building, const Vaultable, const Transform>().each())
        if (const float distance = glm::distance(transform.position, middle); distance < closest) {
            closest = distance;
            over = entity;
        }
    return over;
}

void riskJump(entt::registry& registry, entt::entity player, const Vault& jump) {
    if (const entt::entity over = jumpedOver(registry, jump); over != entt::null) riskAccident(registry, player, typeOf(registry.get<Building>(over).id).jumpAccidents);
}
