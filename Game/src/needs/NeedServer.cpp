#include "needs/Needs.h"

#include "ServerWorld.h"
#include "needs/Meal.h"
#include "player/Player.h"
#include "storage/Storage.h"
#include "storage/StorageTypes.h"
#include "task/Task.h"

#include <algorithm>
#include <optional>
#include <utility>

static void AddNeeds(vox::Scene& scene, vox::ClientId id)
{
    auto player = FindPlayer(scene, id);
    player.Add<Needs>(std::vector<float>(scene.Get<NeedTypes>().GetAll().size()));
    player.Add<Moods>();
}

static void Change(float& need, float amount)
{
    need = std::clamp(need + amount, 0.0f, worstNeed);
}

// How fast each need gets worse now: by itself, and by what his moods add
static std::vector<float> GetGrowth(const std::vector<NeedType>& types, const Needs& needs)
{
    std::vector<float> perMinute;
    for (const NeedType& type : types) perMinute.push_back(type.perMinute);
    for (std::size_t i = 0; i < types.size(); ++i)
    {
        const int level = GetMoodLevel(types[i], needs.list[i]);
        if (level == 0) continue;
        for (const NeedGrowth& growth : types[i].moods[level - 1].adds) perMinute[growth.need] += growth.perMinute;
    }
    return perMinute;
}

// System
static void UpdateNeeds(vox::Scene& scene, float seconds)
{
    for (auto [entity, needs] : scene.Each<Needs>())
    {
        const std::vector<float> perMinute = GetGrowth(scene.Get<NeedTypes>().GetAll(), needs);
        for (std::size_t i = 0; i < perMinute.size(); ++i) Change(needs.list[i], perMinute[i] * seconds / 60);
    }
}

void Eat(vox::Entity player, const Meal& meal)
{
    std::vector<float>& needs = player.Get<Needs>().list;
    for (const NeedRelief& relief : meal.lowers) Change(needs.at(relief.need), -relief.amount);
}

TaskResult FinishTask(vox::Scene& scene, vox::Entity player, const DrinkTask& task)
{
    const vox::Entity source = FindThing(scene, task.source);
    if (!source.IsValid()) return TaskResult::Gone;
    if (!source.Has<Storage>() || !IsInReach(player, source)) return TaskResult::NotPossible;
    const std::optional<Meal>& drink = GetStorageType(scene, source).drink;
    if (!drink) return TaskResult::NotPossible;
    Eat(player, *drink);
    return TaskResult::Done;
}

static std::vector<int> GetMoodLevels(const std::vector<NeedType>& types, const Needs& needs)
{
    std::vector<int> levels;
    for (std::size_t i = 0; i < types.size(); ++i) levels.push_back(GetMoodLevel(types[i], needs.list[i]));
    return levels;
}

// System: how each player feels now. His game gets to know it, but only if it changed.
static void UpdateMoods(vox::Scene& scene, vox::Server& server)
{
    for (auto [entity, player, needs, moods] : scene.Each<Player, Needs, Moods>())
    {
        std::vector<int> levels = GetMoodLevels(scene.Get<NeedTypes>().GetAll(), needs);
        if (levels == moods.levels) continue;
        server.Send(player.id, MoodsMessage{levels});
        moods.levels = std::move(levels);
    }
}

void AddNeedsToServer(ServerWorld& world)
{
    world.server.OnJoin([&world](vox::ClientId id) { AddNeeds(world.scene, id); }); // after the one in PlayerServer.cpp, which creates him
    world.scene.AddSystem("UpdateNeeds", UpdateNeeds);
    world.scene.AddSystem("UpdateMoods", [&world](vox::Scene& scene, float) { UpdateMoods(scene, world.server); });
}
