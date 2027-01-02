#include "player/Player.h"

#include "ServerWorld.h"
#include "needs/Needs.h"
#include "items/Equipment.h"
#include "skills/Skills.h"

#include <vox/network/Replication.h>

#include <algorithm>
#include <deque>

// Component: the inputs of a player that the server has not used yet.
// They don't arrive evenly, sometimes none and then two at once. So a few may wait here for the next ticks.
struct InputQueue
{
    std::deque<PlayerInput> inputs;
    std::uint32_t lastReceived = 0;
    std::uint32_t lastProcessed = 0;
    int allowed = 0; // how many he may use now. He gets one per tick, so nobody can walk faster than the others
};

static constexpr int maxAllowed = 10;           // half a second that he can catch up on, after his connection was bad
static constexpr std::size_t normalWaiting = 2; // with more than this he catches up
static constexpr std::size_t maxWaiting = 4;    // more than this is skipped, and his game puts him back to where he really is

static void CreatePlayer(vox::Scene& scene, vox::ClientId id)
{
    auto entity = scene.CreateEntity();
    entity.Get<vox::Transform>().localPosition.x = static_cast<float>((id - 1) % 8) * 2; // next to each other
    entity.Add<Player>(id);
    entity.Add<vox::Networked>();
    entity.Add<InputQueue>();
    entity.Add<Breath>();
    entity.Add<Looking>();
}

static void RemovePlayer(vox::Scene& scene, vox::ClientId id)
{
    if (auto entity = FindPlayer(scene, id); entity.IsValid()) entity.Destroy();
}

static void ReceiveInput(vox::Scene& scene, vox::ClientId id, const PlayerInputMessage& message)
{
    auto entity = FindPlayer(scene, id);
    if (!entity.IsValid()) return;

    auto& queue = entity.Get<InputQueue>();
    for (const PlayerInput& input : message.inputs)
    {
        if (input.number <= queue.lastReceived) continue; // we have it from an earlier message
        if (queue.inputs.size() >= PlayerInputMessage::maxInputs) break;
        queue.inputs.push_back(input);
        queue.lastReceived = input.number;
    }
}

static PlayerInput TakeInput(InputQueue& queue)
{
    const PlayerInput input = queue.inputs.front();
    queue.inputs.pop_front();
    queue.lastProcessed = input.number;
    return input;
}

// Mostly one input per tick, and more only to catch up.
static void ProcessInputs(vox::Scene& scene, InputQueue& queue, Movement& movement, Looking& looking, const MoveLimits& limits)
{
    queue.allowed = std::min(queue.allowed + 1, maxAllowed);

    bool first = true;
    while (queue.allowed > 0 && !queue.inputs.empty() && (first || queue.inputs.size() > normalWaiting))
    {
        const PlayerInput input = TakeInput(queue);
        movement = MovePlayer(scene, movement, input, limits);
        looking.now = input.looks;
        --queue.allowed;
        first = false;
    }

    while (queue.inputs.size() > maxWaiting) TakeInput(queue); // skipped
}

// Moves everyone. The replication tells it to all clients, and here each player hears about himself.
static void UpdatePlayers(vox::Scene& scene, vox::Server& server)
{
    for (auto [entity, transform, player, queue, breath, looking, equipment, moods, skills] : scene.Each<vox::Transform, Player, InputQueue, Breath, Looking, Equipment, Moods, Skills>())
    {
        Movement movement{transform.localPosition, breath, transform.localRotation.y};
        ProcessInputs(scene, queue, movement, looking, GetMoveLimits(scene, player.id, equipment, moods, skills));
        transform.localPosition = movement.position;
        transform.localRotation.y = movement.angle;
        breath = movement.breath;
        server.Send(player.id, PlayerCorrectionMessage{movement, queue.lastProcessed}, vox::Send::Fast);
    }
}

void AddPlayersToServer(ServerWorld& world)
{
    world.replication.Register<Player>();
    world.server.OnJoin([&world](vox::ClientId id) { CreatePlayer(world.scene, id); });
    world.server.OnLeave([&world](vox::ClientId id) { RemovePlayer(world.scene, id); });
    world.server.On<PlayerInputMessage>([&world](vox::ClientId id, const PlayerInputMessage& message) {
        ReceiveInput(world.scene, id, message);
    });

    world.scene.AddSystem("UpdatePlayers", [&world](vox::Scene& scene, float) { UpdatePlayers(scene, world.server); });
}
