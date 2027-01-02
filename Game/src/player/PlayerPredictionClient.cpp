#include "player/PlayerClient.h"

#include "GameConfig.h"
#include "needs/Needs.h"
#include "items/Equipment.h"
#include "skills/Skills.h"

#include <vox/network/Client.h>

#include <algorithm>

// The same as in UpdatePlayers of the server, but from what it told us about our own player
MoveLimits GetOwnMoveLimits(vox::Scene& scene)
{
    return GetMoveLimits(scene, scene.Get<vox::Client>().GetId(), scene.Get<Equipment>(), scene.Get<Moods>(), scene.Get<Skills>());
}

// The server is right: we start from its position, and do again the inputs that it didn't know yet.
void CorrectPrediction(vox::Scene& scene, Prediction& prediction, const PlayerCorrectionMessage& message)
{
    std::erase_if(prediction.inputs, [&](const PlayerInput& input) { return input.number <= message.lastInput; });

    const MoveLimits limits = GetOwnMoveLimits(scene);
    prediction.movement = message.movement;
    for (const PlayerInput& input : prediction.inputs)
        prediction.movement = MovePlayer(scene, prediction.movement, input, limits);
}

// Moves our player at once, and tells the server. Also when we stand still, so it gets the inputs that were lost.
void SendInput(vox::Scene& scene, float seconds)
{
    for (auto [entity, intent, prediction, interpolation] : scene.Each<PlayerIntent, Prediction, Interpolation>())
    {
        prediction.waiting += seconds;
        const int ticks = static_cast<int>(prediction.waiting / tickSeconds); // to do now, mostly 0 or 1
        if (ticks == 0) continue;
        prediction.waiting -= ticks * tickSeconds;

        const MoveLimits limits = GetOwnMoveLimits(scene);
        for (int i = 0; i < ticks; ++i)
        {
            // The server hasn't answered for a while. We wait, or we would be pulled back a long way.
            if (prediction.inputs.size() >= PlayerInputMessage::maxInputs) break;
            const PlayerInput input{++prediction.lastInput, intent.direction, intent.wantsToRun, intent.looks, intent.angle};
            prediction.inputs.push_back(input);
            prediction.movement = MovePlayer(scene, prediction.movement, input, limits);
        }
        scene.Get<vox::Client>().Send(PlayerInputMessage{prediction.inputs}, vox::Send::Fast);

        // From the last position, which we have just reached. The tick was due a little before this frame,
        // so we are already that far. InterpolatePlayer adds this frame.
        interpolation = {interpolation.to, prediction.movement.position, prediction.waiting - seconds, tickSeconds};
    }
}

void InterpolatePlayer(vox::Scene& scene, float seconds)
{
    for (auto [entity, transform, interpolation] : scene.Each<vox::Transform, Interpolation>())
    {
        interpolation.time += seconds;
        const float progress = std::clamp(interpolation.time / interpolation.duration, 0.0f, 1.0f);
        transform.localPosition = glm::mix(interpolation.from, interpolation.to, progress);
    }
}