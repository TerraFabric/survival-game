#include "agents/zombie/Zombie.h"
#include "ServerWorld.h"
#include <vox/network/Replication.h>
#include "player/Player.h"
#include "agents/Agent.h"
#include <vox/physics/Collision.h>

// What really happens: makes the zombies, and decides what they do.
// What a zombie remembers stays in this file. The player must not know it.

static constexpr float sightRange = 17.0f; // how far a zombie sees the player
static constexpr float stopDistance = 1.5f; // the range that the zombie stops so he can attack
static constexpr float searchDistance = 4.0f;

struct ZombieMemory
{
    glm::vec2 lastSeenPosition{0};
    glm::vec2 lastSeenDirection{0};
    bool hasTarget = false;
};

static void CreateZombie(vox::Scene& scene, glm::vec3 position)
{
    auto entity = scene.CreateEntity();
    entity.Get<vox::Transform>().localPosition = position;
    entity.Add<Zombie>();
    entity.Add<vox::Networked>();
    entity.Add<ZombieMemory>();
}

static void UpdateZombies(vox::Scene& scene, float)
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
            }
            else
            {
                zombieMemory.hasTarget = false;
            }
        }
        const glm::vec2 step = StepToward(zombiePosition, zombieMemory.lastSeenPosition, 2.0f, stopDistance);
        zombieTransform.localPosition.x += step.x;
        zombieTransform.localPosition.z += step.y;
        zombieTransform.localPosition = vox::ResolveCollision(scene, zombieTransform.localPosition, 0.5f, 2.0f);
    }
}

void AddZombiesToServer(ServerWorld& world)
{
    world.replication.Register<Zombie>();
    CreateZombie(world.scene, {6, 0, 6});
    world.scene.AddSystem(UpdateZombies);
}
