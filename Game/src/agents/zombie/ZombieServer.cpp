#include "agents/zombie/Zombie.h"
#include "ServerWorld.h"
#include <vox/network/Replication.h>
#include "player/Player.h"
#include "agents/Agent.h"
#include <vox/physics/Collision.h>
#include <vox/physics/Pathfinding.h>
#include <vector>

// What really happens: makes the zombies, and decides what they do.
// What a zombie remembers stays in this file. The player must not know it.

static constexpr float sightRange = 15.0f; // how far a zombie sees the player
static constexpr float stopDistance = 1.5f; // the range that the zombie stops so he can attack
static constexpr float searchDistance = 4.0f;
static constexpr float walkSpeed = 2.0f; // units per second
static constexpr float zombieRadius = 0.5f;
static constexpr float zombieHeight = 2.0f;

static constexpr float stopMargin = 0.3f;      // the path ends this much closer than stopDistance, so he surely gets near enough
static constexpr float cornerDistance = 0.15f; // this close to a corner he goes on to the next one. In one tick he walks 0.1
static constexpr float newPathSeconds = 0.5f;  // then he looks for a new path, because the player moves

struct ZombieMemory
{
    glm::vec2 lastSeenPosition{0};
    glm::vec2 lastSeenDirection{0};
    bool hasTarget = false;

    std::vector<glm::vec3> corners;
    float untilNewPath = 0;
};

static void CreateZombie(vox::Scene& scene, glm::vec3 position)
{
    auto entity = scene.CreateEntity();
    entity.Get<vox::Transform>().localPosition = position;
    entity.Add<Zombie>();
    entity.Add<vox::Networked>();
    entity.Add<ZombieMemory>();
}

// Looks for a new path from time to time, and leaves out the corners that he has reached. Without a way there are no corners.
static void UpdatePath(vox::Scene& scene, ZombieMemory& memory, glm::vec3 position, float seconds)
{
    memory.untilNewPath -= seconds;
    if (memory.untilNewPath <= 0)
    {
        memory.untilNewPath = newPathSeconds;
        const glm::vec3 goal{memory.lastSeenPosition.x, position.y, memory.lastSeenPosition.y}; // y of the vec2 is z in the world
        memory.corners = vox::FindPath(scene, {position, goal, zombieRadius, zombieHeight, stopDistance - stopMargin});
        if (memory.corners.empty()) memory.hasTarget = false; // he can't get there
    }

    while (!memory.corners.empty() && glm::length(glm::vec2(memory.corners.front().x - position.x, memory.corners.front().z - position.z)) <= cornerDistance)
        memory.corners.erase(memory.corners.begin());
}

static void UpdateZombies(vox::Scene& scene, float seconds)
{
    for (auto [zombieEntity, zombieTransform, zombie, zombieMemory] : scene.Each<vox::Transform, Zombie, ZombieMemory>())
    {
        const glm::vec2 zombiePosition{zombieTransform.localPosition.x, zombieTransform.localPosition.z};
        bool seesPlayer = false;

        for (auto [playerEntity, playerTransform, player] : scene.Each<vox::Transform, Player>())
        {
            const glm::vec2 target{playerTransform.localPosition.x, playerTransform.localPosition.z};
            const float distance = glm::length(target - zombiePosition);
            if (distance > sightRange) continue;
            seesPlayer = true;
            zombieMemory.lastSeenDirection = target - zombieMemory.lastSeenPosition;
            zombieMemory.lastSeenPosition = target;
            zombieMemory.hasTarget = true;
        }

        if (!zombieMemory.hasTarget) continue;
        const float distanceToLastSeen = glm::length(zombieMemory.lastSeenPosition - zombiePosition);
        if (distanceToLastSeen <= stopDistance && !seesPlayer)
        {
            const float directionLength = glm::length(zombieMemory.lastSeenDirection);
            if (directionLength > 0)
            {
                zombieMemory.lastSeenPosition += zombieMemory.lastSeenDirection / directionLength * searchDistance;
                zombieMemory.lastSeenDirection = glm::vec2{0};
                zombieMemory.untilNewPath = 0; // another goal, so another path
            }
            else
            {
                zombieMemory.hasTarget = false;
            }
        }

        if (glm::length(zombieMemory.lastSeenPosition - zombiePosition) <= stopDistance)
        {
            zombieMemory.untilNewPath = 0; // near enough. When the player walks away, he looks for a path at once
            continue;
        }

        UpdatePath(scene, zombieMemory, zombieTransform.localPosition, seconds);
        if (zombieMemory.corners.empty()) continue;

        const glm::vec3 corner = zombieMemory.corners.front();
        const glm::vec2 step = StepToward(zombiePosition, {corner.x, corner.z}, walkSpeed, 0.0f); // 0: a corner is no player, he walks all the way
        zombieTransform.localPosition.x += step.x;
        zombieTransform.localPosition.z += step.y;
        zombieTransform.localPosition = vox::ResolveCollision(scene, zombieTransform.localPosition, zombieRadius, zombieHeight);
    }
}

void AddZombiesToServer(ServerWorld& world)
{
    world.replication.Register<Zombie>();
    CreateZombie(world.scene, {6, 0, 6});
    world.scene.AddSystem(UpdateZombies);
}
