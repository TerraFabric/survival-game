#include "player/PlayerClient.h"

#include "GameConfig.h"
#include "needs/Needs.h"

#include <vox/network/Client.h>

#include <algorithm>

// The server is right: we start from its position, and do again the inputs that it didn't know yet.
void CorrectPrediction(vox::Scene& scene, Prediction& prediction, const PlayerCorrectionMessage& message)
{
    std::erase_if(prediction.inputs, [&](const PlayerInput& input) { return input.number <= message.lastInput; });

    const float speed = GetEffects(scene, scene.Get<Moods>()).walking;
    prediction.position = message.position;
    for (const PlayerInput& input : prediction.inputs)
        prediction.position = MovePlayer(scene, prediction.position, input.direction, speed);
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

        const float speed = GetEffects(scene, scene.Get<Moods>()).walking;
        for (int i = 0; i < ticks; ++i)
        {
            // The server hasn't answered for a while. We wait, or we would be pulled back a long way.
            if (prediction.inputs.size() >= PlayerInputMessage::maxInputs) break;
            prediction.inputs.push_back({++prediction.lastInput, intent.direction});
            prediction.position = MovePlayer(scene, prediction.position, intent.direction, speed);
        }
        scene.Get<vox::Client>().Send(PlayerInputMessage{prediction.inputs}, vox::Send::Fast);

        // From the last position, which we have just reached. The tick was due a little before this frame,
        // so we are already that far. InterpolatePlayer adds this frame.
        interpolation = {interpolation.to, prediction.position, prediction.waiting - seconds, tickSeconds};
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