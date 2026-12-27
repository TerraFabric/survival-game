#pragma once
#include <glm/glm.hpp>

// Components that only this game needs. Transform and Sprite come from the engine.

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

// Keeps turning, like a wheel.
struct Spin {
    float speed = 1; // radians per second, around z
};
