#include "skills/Skills.h"

#include "ServerWorld.h"
#include "player/Player.h"
#include "skills/SkillTypes.h"

#include <utility>

// Component: the last SkillsMessage of a player, to see if something is different now.
struct SentSkills
{
    vox::Bytes bytes;
};

static void AddSkills(vox::Scene& scene, vox::ClientId id)
{
    auto player = FindPlayer(scene, id);
    player.Add<Skills>(std::vector<Skill>(scene.Get<SkillTypes>().GetAll().size()));
    player.Add<SentSkills>();
}

// System: tells each player his own skills, but only if they changed.
static void SendSkills(vox::Scene& scene, vox::Server& server)
{
    for (auto [entity, player, skills, sent] : scene.Each<Player, Skills, SentSkills>())
    {
        const SkillsMessage message{skills.list};
        vox::Bytes bytes = vox::ToBytes(message);
        if (bytes == sent.bytes) continue;
        server.Send(player.id, message);
        sent.bytes = std::move(bytes);
    }
}

void AddSkillsToServer(ServerWorld& world)
{
    world.server.OnJoin([&world](vox::ClientId id) { AddSkills(world.scene, id); }); // after the one in PlayerServer.cpp, which creates him
    world.scene.AddSystem([&world](vox::Scene& scene, float) { SendSkills(scene, world.server); });
}
