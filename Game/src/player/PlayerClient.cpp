#include "player/PlayerClient.h"

#include "shapes/Shapes.h"

#include <vox/network/Client.h>
#include <vox/network/Replication.h>
#include <vox/scene/Components.h>

#include <memory>

// Data of the scene: how players look, until there is a real model.
struct PlayerMeshes
{
    std::shared_ptr<const vox::Mesh> mine;
    std::shared_ptr<const vox::Mesh> others;
};

// System: the replication brings the players, but only we know how they look, and which one is ours.
static void PreparePlayers(vox::Scene& scene, float)
{
    const auto& meshes = scene.Get<PlayerMeshes>();
    for (auto [entity, transform, player] : scene.Each<vox::Transform, Player>())
    {
        if (entity.Has<vox::MeshRenderer>()) continue; // done

        const bool isMe = player.id == scene.Get<vox::Client>().GetId();
        entity.Add<vox::MeshRenderer>(isMe ? meshes.mine : meshes.others);
        if (!isMe) continue;

        entity.Remove<vox::TransformHistory>(); // from here on we move him, not the replication
        entity.Add<PlayerIntent>();
        entity.Add<Prediction>(transform.localPosition);
        entity.Add<Interpolation>(transform.localPosition, transform.localPosition);
    }
}

void AddPlayersToClient(vox::Scene& scene)
{
    const glm::vec3 size(0.8f, 1.8f, 0.8f);
    scene.Add<PlayerMeshes>(CreateBox(size, {0.25f, 0.45f, 0.75f}), CreateBox(size, {0.80f, 0.45f, 0.20f}));

    scene.Get<vox::Client>().On<PlayerCorrectionMessage>([&scene](const PlayerCorrectionMessage& message)
    {
        for (auto [entity, prediction] : scene.Each<Prediction>()) CorrectPrediction(scene, prediction, message); // only one
    });

    scene.Get<vox::ClientReplication>().Register<Player>();

    // They run in this order.
    scene.AddSystem(PreparePlayers);
    scene.AddSystem(ReadPlayerIntent);
    scene.AddSystem(SendInput);
    scene.AddSystem(InterpolatePlayer);
}