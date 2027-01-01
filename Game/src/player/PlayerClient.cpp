#include "player/PlayerClient.h"

#include "shapes/Shapes.h"
#include "task/TaskClient.h"

#include <vox/network/Client.h>
#include <vox/network/Replication.h>
#include <vox/scene/Components.h>
#include <vox/ui/ScreenPosition.h>

#include <memory>

static constexpr glm::vec4 behindThings{0.62f, 0.72f, 0.85f, 0.55f}; // the color of our player where a wall or something else hides him

// Data of the scene: how players look, until there is a real model.
struct PlayerMeshes
{
    std::shared_ptr<const vox::Mesh> mine;
    std::shared_ptr<const vox::Mesh> others;
    std::shared_ptr<const vox::Mesh> face; // in front of his head, so one sees where he looks
};

std::optional<glm::ivec2> GetHeadOnScreen(vox::Scene& scene)
{
    for (auto [entity, transform, intent] : scene.Each<vox::Transform, PlayerIntent>()) // only our player
        return vox::GetScreenPosition(scene, transform.localPosition + glm::vec3(0, playerHeight, 0));
    return {};
}

static void AddFace(vox::Scene& scene, vox::Entity player, const std::shared_ptr<const vox::Mesh>& mesh)
{
    auto face = scene.CreateEntity();
    face.SetParent(player);
    face.Get<vox::Transform>().localPosition = {0, 1.25f, 0.42f};
    face.Add<vox::MeshRenderer>(mesh);
    face.Get<vox::MeshRenderer>().hiddenColor = player.Get<vox::MeshRenderer>().hiddenColor;
    face.Get<vox::MeshRenderer>().keepsBrightness = player.Get<vox::MeshRenderer>().keepsBrightness;
}

// System: the replication brings the players, but only we know how they look, and which one is ours.
static void PreparePlayers(vox::Scene& scene, float)
{
    const auto& meshes = scene.Get<PlayerMeshes>();
    for (auto [entity, transform, player] : scene.Each<vox::Transform, Player>())
    {
        if (entity.Has<vox::MeshRenderer>()) continue; // done

        const bool isMe = player.id == scene.Get<vox::Client>().GetId();
        entity.Add<vox::MeshRenderer>(isMe ? meshes.mine : meshes.others);
        if (isMe) entity.Get<vox::MeshRenderer>().hiddenColor = behindThings; // not for others: it would give away who hides
        entity.Get<vox::MeshRenderer>().keepsBrightness = isMe; // what he sees starts in front of him, and he would be dark himself
        AddFace(scene, entity, meshes.face);
        if (!isMe) continue;

        entity.Remove<vox::TransformHistory>(); // from here on we move him, not the replication
        entity.Add<PlayerIntent>();
        entity.Add<TaskQueue>();
        entity.Add<Prediction>(Movement{transform.localPosition});
        entity.Add<Interpolation>(transform.localPosition, transform.localPosition);
    }
}

void AddPlayersToClient(vox::Scene& scene)
{
    const glm::vec3 size(0.8f, 1.8f, 0.8f), faceSize(0.56f, 0.4f, 0.1f);
    scene.Add<PlayerMeshes>(CreateBox(size, {0.25f, 0.45f, 0.75f}), CreateBox(size, {0.80f, 0.45f, 0.20f}), CreateBox(faceSize, {0.85f, 0.68f, 0.52f}));

    scene.Get<vox::Client>().On<PlayerCorrectionMessage>([&scene](const PlayerCorrectionMessage& message) {
        for (auto [entity, prediction] : scene.Each<Prediction>()) CorrectPrediction(scene, prediction, message); // only one
    });

    scene.Get<vox::ClientReplication>().Register<Player>();

    // They run in this order.
    scene.AddSystem("PreparePlayers", PreparePlayers);
    scene.AddSystem("ReadPlayerIntent", ReadPlayerIntent);
    scene.AddSystem("UpdateTasks", UpdateTasks);
    scene.AddSystem("UpdateLooking", UpdateLooking);
    scene.AddSystem("SayTooHeavy", SayTooHeavy);
    scene.AddSystem("SendInput", SendInput);
    scene.AddSystem("InterpolatePlayer", InterpolatePlayer);
}
