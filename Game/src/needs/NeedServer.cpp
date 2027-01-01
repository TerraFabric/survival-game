#include "needs/Needs.h"

#include "ServerWorld.h"
#include "items/ItemTypes.h"
#include "needs/NeedTypes.h"
#include "player/Player.h"

#include <algorithm>

// Component: the levels that his game knows. Empty until the first message
struct SentMoods
{
    std::vector<int> levels;
};

static void AddNeeds(vox::Scene& scene, vox::ClientId id)
{
    auto player = FindPlayer(scene, id);
    player.Add<Needs>(std::vector<float>(scene.Get<NeedTypes>().GetAll().size()));
    player.Add<SentMoods>();
}

// System: every need gets worse with time.
static void UpdateNeeds(vox::Scene& scene, float seconds)
{
    const std::vector<NeedType>& types = scene.Get<NeedTypes>().GetAll();
    for (auto [entity, needs] : scene.Each<Needs>())
        for (std::size_t i = 0; i < types.size(); ++i)
            needs.list[i] = std::min(needs.list[i] + types[i].perMinute * seconds / 60, worstNeed);
}

void Eat(vox::Entity player, const Meal& meal)
{
    std::vector<float>& needs = player.Get<Needs>().list;
    for (const NeedRelief& relief : meal.lowers) needs.at(relief.need) = std::clamp(needs.at(relief.need) - relief.amount, 0.0f, worstNeed);
}

static std::vector<int> GetMoodLevels(const std::vector<NeedType>& types, const Needs& needs)
{
    std::vector<int> levels;
    for (std::size_t i = 0; i < types.size(); ++i) levels.push_back(GetMoodLevel(types[i], needs.list[i]));
    return levels;
}

// System: tells each player how he feels, but only if it changed.
static void SendMoods(vox::Scene& scene, vox::Server& server)
{
    for (auto [entity, player, needs, sent] : scene.Each<Player, Needs, SentMoods>())
    {
        const std::vector<int> levels = GetMoodLevels(scene.Get<NeedTypes>().GetAll(), needs);
        if (levels == sent.levels) continue;
        server.Send(player.id, MoodsMessage{levels});
        sent.levels = levels;
    }
}

void AddNeedsToServer(ServerWorld& world)
{
    world.server.OnJoin([&world](vox::ClientId id) { AddNeeds(world.scene, id); }); // after the one in PlayerServer.cpp, which creates him
    world.scene.AddSystem(UpdateNeeds);
    world.scene.AddSystem([&world](vox::Scene& scene, float) { SendMoods(scene, world.server); });
}
