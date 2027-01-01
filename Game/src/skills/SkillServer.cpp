#include "skills/Skills.h"

#include "ServerWorld.h"
#include "items/Containers.h"
#include "items/Equipment.h"
#include "items/ItemTypes.h"
#include "needs/Needs.h"
#include "player/Player.h"
#include "skills/SkillTypes.h"

#include <cmath>
#include <utility>

static constexpr float heavyPart = 0.5f;         // a load is heavy from this part of what he can carry
static constexpr float experiencePerUnit = 0.125f; // for walking one unit with as much as he can carry

// Component: the last SkillsMessage of a player, to see if something is different now.
struct SentSkills
{
    vox::Bytes bytes;
};

// Component: where he was in the last tick.
struct LastPosition
{
    glm::vec3 position{0};
};

static void AddSkills(vox::Scene& scene, vox::ClientId id)
{
    auto player = FindPlayer(scene, id);
    player.Add<Skills>(std::vector<Skill>(scene.Get<SkillTypes>().GetAll().size()));
    player.Add<SentSkills>();
    player.Add<LastPosition>(player.GetWorldPosition());
}

// From 0 to 1: how much of what he can carry at his best is in his hands. So he doesn't learn faster when he is hungry. A tool is no load.
static float GetLoad(const ItemTypes& types, const Equipment& equipment, float mostWeight)
{
    if (!equipment.hands || !types.Get(equipment.hands->type).isBulky) return 0;
    return GetWeight(types, *equipment.hands) / mostWeight;
}

// System: he gets stronger when he walks with a heavy load, and then he can carry more.
// It looks at where he really got to, so walking against a wall doesn't help.
static void TrainStrength(vox::Scene& scene, std::uint16_t strength)
{
    for (auto [entity, transform, equipment, skills, moods, last] : scene.Each<vox::Transform, Equipment, Skills, Moods, LastPosition>())
    {
        const float walked = glm::distance(transform.localPosition, last.position);
        last.position = transform.localPosition;

        const float load = GetLoad(scene.Get<ItemTypes>(), equipment, GetMaxWeightInHands(skills.list[strength].level));
        if (load >= heavyPart) AddExperience(skills.list[strength], walked * load * experiencePerUnit);
        equipment.maxWeightInHands = GetMaxWeightInHands(skills.list[strength].level) * GetEffects(scene, moods).carrying;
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
    const std::uint16_t strength = world.scene.Get<SkillTypes>().GetNumber("strength"); // throws if it isn't in the file
    world.scene.AddSystem([strength](vox::Scene& scene, float) { TrainStrength(scene, strength); });
    world.scene.AddSystem([&world](vox::Scene& scene, float) { SendSkills(scene, world.server); });
}
