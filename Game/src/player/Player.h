#pragma once

#include <vox/network/Handshake.h>
#include <vox/scene/Scene.h>

#include <cstddef>
#include <cstdint>
#include <glm/glm.hpp>
#include <vector>

class ServerWorld;

inline constexpr float playerRadius = 0.5f; // in units
inline constexpr float playerHeight = 2.0f;

// How a player walks, from the key to the picture:
//
//     CLIENT                                       SERVER, PlayerServer.cpp
//     ReadPlayerIntent: from the keys
//       to PlayerIntent
//     SendInput: moves our player at
//       once (Prediction)
//       PlayerInputMessage             ------->    ReceiveInput: puts it into the InputQueue
//                                                  UpdatePlayers: moves everyone
//     CorrectPrediction: the server    <-------      PlayerCorrectionMessage, only about himself
//       is right
//     InterpolatePlayer: shows us
//     The others                       <-------    the replication of the engine
//
// A tick is one update of the server, see tickSeconds. Everything that travels ends with "Message".

// Component, on both sides: a person who plays. The server has all of them, and each game has a copy of them.
struct Player
{
    vox::ClientId id = 0;

    static constexpr const char* name = "Player";
    void Fields(auto& fields) { fields(id); }
};

// What a player does in one tick.
struct PlayerInput
{
    std::uint32_t number = 0; // 1, 2, 3 and so on, so both sides know which one they talk about
    glm::vec2 direction{0};   // x and z in the world
    void Fields(auto& fields) { fields(number, direction); }
};

// From the server to one player, in every tick: where he really is, so his game can correct its Prediction.
struct PlayerCorrectionMessage
{
    static constexpr const char* name = "PlayerCorrectionMessage";
    glm::vec3 position{0};
    std::uint32_t lastInput = 0; // the number of his newest input that is already in the position
    void Fields(auto& fields) { fields(position, lastInput); }
};

// From the game to the server, in every tick. The game never says where its player is, only what he does.
// It has all inputs that the server hasn't confirmed: if one message gets lost, the next one repairs it.
struct PlayerInputMessage
{
    static constexpr const char* name = "PlayerInputMessage";
    static constexpr std::size_t maxInputs = 40; // two seconds
    std::vector<PlayerInput> inputs;             // the oldest one first
    void Fields(auto& fields) { fields(inputs); }
};

vox::Entity FindPlayer(vox::Scene& scene, vox::ClientId id); // not valid if he left

// Where he is after one tick. The game shows the result of this at once, and the server does it again to decide.
// So it may only use what both of them know, or the player would be pulled back all the time.
// speed: the part of the full one that he has now, see MoodEffects::walking
glm::vec3 MovePlayer(vox::Scene& scene, glm::vec3 position, glm::vec2 direction, float speed);

void AddPlayersToServer(ServerWorld& world);
void AddPlayersToClient(vox::Scene& scene); // the scene needs a vox::Client
