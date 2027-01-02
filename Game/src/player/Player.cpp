#include "player/Player.h"

#include <algorithm>
#include <cmath>

#include <vox/physics/Collision.h>
#include "GameConfig.h"
#include "items/Equipment.h"
#include "needs/Needs.h"
#include "skills/Skills.h"
#include "skills/SkillTypes.h"
#include "storage/Carry.h"

static constexpr float walkSpeed = 4;                   // units per second
static constexpr float runningSpeed = 6.5f;
static constexpr float lookingSpeed = 2.5f;             // while he looks towards the mouse

static constexpr float secondsToRecover = 30;           // all of it, while he stands
static constexpr float secondsToRecoverWalking = 60;    
static constexpr float breathToRunAgain = 0.3f;         // once he was exhausted. Or he would start and stop all the time

static constexpr float mostLoadToRun = 0.5f;            // with more he can only walk
static constexpr float leastSpeed = 0.4f;               // the part of the speed that is left with the heaviest load
static constexpr float pushingPart = 0.5f;              // of the speed, while he pushes furniture. Its weight makes it even less
static constexpr float costOfMostLoad = 2;              // with that load, running takes so many times the breath

static constexpr float costOfStrain = 1;                // walking with furniture a little too heavy for him takes the breath of running
static constexpr float costOfMostStrain = 3;            // and so many times that, with twice what he can carry
static constexpr float exhaustedPart = 0.3f;            // of the speed, when he carries it without any breath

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
    else if (moves && limits.strains)
    {
        // Once he is exhausted it costs nothing more, but to get his breath back he has to stand still
        if (!breath.exhausted) breath.left -= tickSeconds / limits.secondsOfRunning * glm::mix(costOfStrain, costOfMostStrain, limits.load - 1);
    }
    else
        breath.left += tickSeconds / (moves ? secondsToRecoverWalking : secondsToRecover);
    breath.left = std::clamp(breath.left, 0.0f, 1.0f);

    if (breath.left == 0) breath.exhausted = true;
    if (breath.left >= breathToRunAgain) breath.exhausted = false;

    return runs;
}

MoveLimits GetMoveLimits(vox::Scene& scene, vox::ClientId player, const Equipment& equipment, const Moods& moods, const Skills& skills)
{
    const std::uint16_t fitness = scene.Get<SkillTypes>().GetNumber("fitness");
    const float load = GetLoad(scene.Get<ItemTypes>(), equipment, equipment.maxWeightInHands);
    const vox::Entity furniture = FindCarried(scene, player);
    const bool pushes = furniture.IsValid() && IsPushed(furniture);
    const bool carries = furniture.IsValid() && !pushes;
    return {
        .speed = GetEffects(scene, moods).walking * GetSpeedWithLoad(load) * (pushes ? pushingPart : 1),
        .load = load,
        .strains = carries && load > 1,
        .pushed = pushes ? furniture : vox::Entity(),
        .secondsOfRunning = GetSecondsOfRunning(skills.GetLevel(fitness)),
    };
}

bool IsTooHeavyToRun(const MoveLimits& limits)
{
    return limits.load > mostLoadToRun || limits.pushed.IsValid();
}

Movement MovePlayer(vox::Scene& scene, Movement movement, const PlayerInput& input, const MoveLimits& limits)
{
    // Someone who cheats could send a long one, to be faster than the others.
    glm::vec2 direction = input.direction;
    const float length = glm::length(direction);
    if (length > 1) direction /= length;

    const bool runs = UpdateBreath(movement.breath, input, limits);
    float fullSpeed = runs ? runningSpeed : input.looks ? lookingSpeed : walkSpeed;
    if (limits.strains && movement.breath.exhausted) fullSpeed *= exhaustedPart;
    if (std::isfinite(input.angle)) movement.angle = input.angle; // from the network it can be anything
    const glm::vec3 wanted = movement.position + glm::vec3(direction.x, 0, direction.y) * fullSpeed * limits.speed * tickSeconds;
    if (limits.pushed.IsValid())
        movement.position = PushFurniture(scene, limits.pushed, movement.position, wanted);
    else
        movement.position = vox::ResolveCollision(scene, wanted, playerRadius, playerHeight);
    return movement;
}
