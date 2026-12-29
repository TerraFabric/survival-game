#pragma once
#include "health.h"
#include <entt/entt.hpp>
#include <string>
#include <vector>

// What zombies are. The types come from assets/data/zombies.json. How they think is in server/zombies.h.

struct ZombieType {
    std::string id, name;
    float health;
    float speed;  // units per second, when it is after someone
    float sees;   // units
    float reach;  // units, from its middle to that of who it grabs
    float seconds; // of one attack
    std::vector<Accident> attack; // what each one can do to a player
    std::vector<std::string> wears; // the ids of its clothes. They are on its body when it is dead
};

// The place of a type in the list.
enum class ZombieId : int {};

void loadZombies(); // after the health and items. Throws if there is a mistake in the file
int zombieTypeCount();
const ZombieType& typeOf(ZombieId id);
ZombieId findZombie(const std::string& id); // throws if there is none

// On every zombie, and it stays on the body of a dead one. That is also a Corpse.
struct Zombie {
    enum Doing { Stand, Walk, Attack, Stagger, Rise, Climb }; // Rise: it was a body until now, and gets up. Climb: through a window
    ZombieId id;
    float health = 0;
    int hits = 0; // that it ever got, so a client notices a new one
    Doing doing = Stand;
    float time = 0; // seconds since that began
    float speed = 0;
};
// What it wears and has while it walks, and nobody can take it then. On its body, that is in a Container.
struct Belongings {
    std::vector<entt::entity> items;
};

const float zombieAttackLands = 0.5f; // the part of its attack where it hits, as in its clip
const float staggerSeconds = 0.6f;    // after a hit
const float riseSeconds = 2.5f;
const float climbSeconds = 2.5f;      // a lot slower than a player

// Everything that changes when a zombie moves. The server sends it 20 times per second.
struct ZombieState {
    glm::vec3 position;
    float angle;
    int hits;
    Zombie::Doing doing;
    float time, speed;
};
