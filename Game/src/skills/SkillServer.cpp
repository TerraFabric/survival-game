#include "skills/Skills.h"

#include "ServerWorld.h"
#include "items/Equipment.h"
#include "items/ItemTypes.h"
#include "needs/Needs.h"
#include "player/Player.h"
#include "skills/SkillTypes.h"

#include <algorithm>
#include <cmath>
#include <utility>

static constexpr float heavyPart = 0.5f;            // a load is heavy from this part of what he can carry
static constexpr float strengthPerUnit = 0.125f;    // experience for walking one unit with as much as he can carry
static constexpr float fitnessPerUnit = 0.15f;      // experience for running one unit
static constexpr float strenghtPerUnitRun = 0.02f;  // the same. Carrying is much better for it

// For seeing more: walking one unit, and the same while he looks around. Not running, then he only sees where he goes
static constexpr float perceptionPerUnit = 0.1f;
static constexpr float perceptionPerUnitLooking = 0.3f;

// The numbers of the skills that moving trains, see SkillTypes
struct TrainedSkills
{
    std::uint16_t strength, fitness, perception;
};

// Component: the last SkillsMessage of a player, to see if something is different now.
struct SentSkills
{
    vox::Bytes bytes;
};

// Component: where he was in the last tick, and how much breath he had
struct LastMovement
{
    Movement movement;
};

static void AddSkills(vox::Scene& scene, vox::ClientId id)
{
    auto player = FindPlayer(scene, id);
    auto& skills = player.Add<Skills>();
    for (const SkillType& type : scene.Get<SkillTypes>().GetAll()) skills.list.push_back({type.startLevel});
    player.Add<SentSkills>();
    player.Add<LastMovement>(Movement{player.GetWorldPosition()});
}

// He gets stronger when he walks with a heavy load, and then he can carry more.
static void TrainStrength(const ItemTypes& types, const Equipment& equipment, Skill& strength, float distance)
{
    // Of what he can carry at his best. So he doesn't learn faster when he is hungry
    const float load = std::min(GetLoad(types, equipment, GetMaxWeightInHands(strength.level)), 1.0f); // a full wardrobe is no better than what he can just carry
    if (load >= heavyPart) AddExperience(strength, distance * load * strengthPerUnit);
}

// System: what he learns from walking and running.
// It looks at where he really got to, so moving against a wall doesn't help.
static void TrainByMoving(vox::Scene& scene, const TrainedSkills& numbers)
{
    for (auto [entity, transform, breath, looking, equipment, skills, moods, last] : scene.Each<vox::Transform, Breath, Looking, Equipment, Skills, Moods, LastMovement>())
    {
        const float distance = glm::distance(transform.localPosition, last.movement.position);
        const bool ran = breath.left < last.movement.breath.left; // only running costs breath
        last.movement = {transform.localPosition, breath};
        Skill& strength = skills.list[numbers.strength];

        TrainStrength(scene.Get<ItemTypes>(), equipment, strength, distance);
        if (ran)
        {
            AddExperience(skills.list[numbers.fitness], distance * fitnessPerUnit);
            AddExperience(strength, distance * strenghtPerUnitRun);
        }
        else
            AddExperience(skills.list[numbers.perception], distance * (looking.now ? perceptionPerUnitLooking : perceptionPerUnit));
        equipment.maxWeightInHands = GetMaxWeightInHands(strength.level) * GetEffects(scene, moods).carrying;
    }
}

// System: tells each player his own skills, but only if they changed.
static void SendSkills(vox::Scene& scene, vox::Server& server)
{
    for (auto [entity, player, skills, sent] : scene.Each<Player, Skills, SentSkills>())
    {
        SkillsMessage message{skills.list};
        for (Skill& skill : message.skills) skill.experience = std::floor(skill.experience); // or it would be a message in every tick while he walks
        vox::Bytes bytes = vox::ToBytes(message);
        if (bytes == sent.bytes) continue;
        server.Send(player.id, message);
        sent.bytes = std::move(bytes);
    }
}

void AddSkillsToServer(ServerWorld& world)
{
    world.server.OnJoin([&world](vox::ClientId id) { AddSkills(world.scene, id); }); // after the one in PlayerServer.cpp, which creates him
    const auto& types = world.scene.Get<SkillTypes>();
    const TrainedSkills numbers{types.GetNumber("strength"), types.GetNumber("fitness"), types.GetNumber("perception")}; // throws if one isn't in the file
    world.scene.AddSystem("TrainByMoving", [numbers](vox::Scene& scene, float) { TrainByMoving(scene, numbers); });
    world.scene.AddSystem("SendSkills", [&world](vox::Scene& scene, float) { SendSkills(scene, world.server); });
}
