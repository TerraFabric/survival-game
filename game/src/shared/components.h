#pragma once
#include <glm/glm.hpp>

// What the rules know about the world. How it looks is up to the client, so nothing here is about drawing.
// Transform comes from the engine.

constexpr float mapSize = 64; // units, around the middle of the world

// Something that belongs to the map. The client picks a shape for each kind.
struct Prop {
    enum Kind { Windmill, Fence, Tree, Bush, DarkBush, Crate } kind;
};

struct Player {
    float walkSpeed = 2; // units per second
    float runSpeed = 4;
    // How fast the clips go by themselves. Other speeds play them faster or slower.
    float walkClipSpeed = 1.6f;
    float runClipSpeed = 5;
};

// Can be jumped over from the front and the back (its z sides). It needs a box Collider.
struct Vaultable {};

// On something that is jumping over a Vaultable right now, and removed when it lands.
struct Vault {
    glm::vec3 from, to;
    float time = 0; // seconds since the start
};
