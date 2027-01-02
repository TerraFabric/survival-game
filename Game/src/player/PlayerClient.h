#pragma once

#include "player/Player.h"

#include <cstdint>
#include <glm/glm.hpp>
#include <optional>
#include <vector>

// What the Client.cpp files of the player share. The three components are only on our own player.

// Component: what we want to do. It is written from the keys, and nothing after that knows about keys.
struct PlayerIntent
{
    glm::vec2 direction{0};     // x and z in the world, never longer than 1
    bool wantsToRun = false;
    bool looks = false;         // towards the mouse, while he holds the key
    float angle = 0;            // where his front points to, see GetFront
    bool saidTooHeavy = false;  // since he wants to run. So he says it once, and not in every frame
};

// Component: a player gets a new position 20 times per second, but we draw more often.
// So he glides from one position to the next.
struct Interpolation
{
    glm::vec3 from{0};
    glm::vec3 to{0};
    float time = 0;     // seconds since he started at "from"
    float duration = 1; // seconds until he is at "to"
};

// Component: We don't wait for the server to move him: we do the same as it will do,
// and correct it when the answer comes.
struct Prediction
{
    Movement movement;               // after all of our inputs
    std::vector<PlayerInput> inputs; // that the server hasn't confirmed, the oldest one first
    std::uint32_t lastInput = 0;     // the number of the newest one
    float waiting = 0;               // seconds that were too short for a tick
};

// PlayerClient.cpp
std::optional<glm::ivec2> GetHeadOnScreen(vox::Scene& scene); // of our player, in pixels of the ui. Ask after the camera has moved

// PlayerIntentClient.cpp
void ReadPlayerIntent(vox::Scene& scene, float seconds); // system: from the keys to PlayerIntent
void SayTooHeavy(vox::Scene& scene, float seconds);      // system: why he only walks. After the tasks, they can walk too

// PlayerLookClient.cpp
void UpdateLooking(vox::Scene& scene, float seconds);    // system: turns him to where he walks, or to the mouse. After the tasks, they can walk too

// PlayerPredictionClient.cpp
void SendInput(vox::Scene& scene, float seconds);         // system: from PlayerIntent to Prediction and to the server
void InterpolatePlayer(vox::Scene& scene, float seconds); // system: from Prediction to what we see
void CorrectPrediction(vox::Scene& scene, Prediction& prediction, const PlayerCorrectionMessage& message);
MoveLimits GetOwnMoveLimits(vox::Scene& scene);           // of our player
