#pragma once

#include <vox/network/Handshake.h>
#include <vox/scene/Scene.h>

#include <cstddef>
#include <cstdint>
#include <glm/glm.hpp>
#include <vector>

class ServerWorld;
struct Equipment;
struct Moods;
struct Skills;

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
    bool wantsToRun = false;
    bool looks = false;       // towards the mouse, so he walks slowly in any direction
    float angle = 0;          // where his front points to, see GetFront
    void Fields(auto& fields) { fields(number, direction, wantsToRun, looks, angle); }
};

// Running costs breath, and so does carrying furniture that is heavy for him. Walking or resting gives it back. On the server a component of each player
struct Breath
{
    float left = 1;            // from 0 to 1
    bool exhausted = false;    // it was all gone, and he can't run until he has enough again
    void Fields(auto& fields) { fields(left, exhausted); }
};

// Component of each player on the server: does he look towards the mouse, in his last input?
struct Looking
{
    bool now = false;
};

// All that changes with every PlayerInput. The game predicts it, and the server decides
struct Movement
{
    glm::vec3 position{0};
    Breath breath;
    float angle = 0; // around y, in radians
    void Fields(auto& fields) { fields(position, breath, angle); }
};

// What makes him slower or tired sooner. It doesn't change with every input, so it doesn't travel with it: both sides know it already
struct MoveLimits
{
    float speed = 1;                // the part of the full one that he has now, from his moods and his load
    float load = 0;                 // the part of what he can carry that is in his hands, see GetLoad. Furniture can be more than 1
    bool strains = false;           // he carries furniture with more than he can carry easily. That costs breath
    vox::Entity pushed;             // the furniture that he pushes, see Carry.h. Not valid: none
    float secondsOfRunning = 30;    // with full breath and empty hands, see GetSecondsOfRunning
};

// From the server to one player, in every tick: where he really is, so his game can correct its Prediction.
struct PlayerCorrectionMessage
{
    static constexpr const char* name = "PlayerCorrectionMessage";
    Movement movement;
    std::uint32_t lastInput = 0; // the number of his newest input that is already in the position
    void Fields(auto& fields) { fields(movement, lastInput); }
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

glm::vec2 GetFront(float angle); // the way that someone with this angle looks, x and z in the world

vox::Entity FindPlayer(vox::Scene& scene, vox::ClientId id); // not valid if he left

// Where he is after one tick. The game shows the result of this at once, and the server does it again to decide.
// So it may only use what both of them know, or the player would be pulled back all the time.
Movement MovePlayer(vox::Scene& scene, Movement movement, const PlayerInput& input, const MoveLimits& limits);
MoveLimits GetMoveLimits(vox::Scene& scene, vox::ClientId player, const Equipment& equipment, const Moods& moods, const Skills& skills);
bool IsTooHeavyToRun(const MoveLimits& limits);

void AddPlayersToServer(ServerWorld& world);
void AddPlayersToClient(vox::Scene& scene); // the scene needs a vox::Client
