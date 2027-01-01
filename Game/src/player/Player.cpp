#include "player/Player.h"

#include <algorithm>
#include <cmath>

#include <vox/physics/Collision.h>
#include "GameConfig.h"
#include "items/Equipment.h"
#include "needs/Needs.h"
#include "skills/Skills.h"
#include "skills/SkillTypes.h"

static constexpr float walkSpeed = 4;                   // units per second
static constexpr float runningSpeed = 6.5f;
static constexpr float lookingSpeed = 2.5f;             // while he looks towards the mouse

static constexpr float secondsToRecover = 30;           // all of it, while he stands
static constexpr float secondsToRecoverWalking = 60;    
static constexpr float breathToRunAgain = 0.3f;         // once he was exhausted. Or he would start and stop all the time

static constexpr float mostLoadToRun = 0.5f;            // with more he can only walk
static constexpr float leastSpeed = 0.4f;               // the part of the speed that is left with the heaviest load
static constexpr float costOfMostLoad = 2;              // with that load, running takes so many times the breath

glm::vec2 GetFront(float angle)
{
    return {std::sin(angle), std::cos(angle)}; // as z of a Transform that is turned around y
}

vox::Entity FindPlayer(vox::Scene& scene, vox::ClientId id)
{
    for (auto [entity, player] : scene.Each<Player>())
        if (player.id == id) return entity;
    return {};
}

// With more than he can carry he gets slower: twice as much, half as fast
static float GetSpeedWithLoad(float load)
{
    return load > 1 ? std::max(1 / load, leastSpeed) : 1;
}

// Changes his breath by one tick. Returns if he really runs
static bool UpdateBreath(Breath& breath, const PlayerInput& input, const MoveLimits& limits)
{
    const bool moves = input.direction != glm::vec2(0);
    const bool runs = input.wantsToRun && !input.looks && moves && !breath.exhausted && !IsTooHeavyToRun(limits);

    if(runs)
        breath.left -= tickSeconds / limits.secondsOfRunning * glm::mix(1.0f, costOfMostLoad, limits.load / mostLoadToRun);
    else
        breath.left += tickSeconds / (moves ? secondsToRecoverWalking : secondsToRecover);
    breath.left = std::clamp(breath.left, 0.0f, 1.0f);

    if (breath.left == 0) breath.exhausted = true;
    if (breath.left >= breathToRunAgain) breath.exhausted = false;

    return runs;
}

MoveLimits GetMoveLimits(vox::Scene& scene, const Equipment& equipment, const Moods& moods, const Skills& skills)
{
    const std::uint16_t fitness = scene.Get<SkillTypes>().GetNumber("fitness");
    const float load = GetLoad(scene.Get<ItemTypes>(), equipment, equipment.maxWeightInHands);
    return {
        .speed = GetEffects(scene, moods).walking * GetSpeedWithLoad(load),
        .load = load,
        .secondsOfRunning = GetSecondsOfRunning(skills.GetLevel(fitness)),
    };
}

bool IsTooHeavyToRun(const MoveLimits& limits)
{
    return limits.load > mostLoadToRun;
}

Movement MovePlayer(vox::Scene& scene, Movement movement, const PlayerInput& input, const MoveLimits& limits)
{
    // Someone who cheats could send a long one, to be faster than the others.
    glm::vec2 direction = input.direction;
    const float length = glm::length(direction);
    if (length > 1) direction /= length;

    const bool runs = UpdateBreath(movement.breath, input, limits);
    const float fullSpeed = runs ? runningSpeed : input.looks ? lookingSpeed : walkSpeed;
    if (std::isfinite(input.angle)) movement.angle = input.angle; // from the network it can be anything
    movement.position += glm::vec3(direction.x, 0, direction.y) * fullSpeed * limits.speed * tickSeconds;
    movement.position = vox::ResolveCollision(scene, movement.position, playerRadius, playerHeight);
    return movement;
}
