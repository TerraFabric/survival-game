#pragma once

// Components that only this game needs. Transform and Sprite come from the engine.

struct Player {
    float walkSpeed = 2; // units per second
    float runSpeed = 4;
    // How fast the clips go by themselves. Other speeds play them faster or slower.
    float walkClipSpeed = 1.6f;
    float runClipSpeed = 5;
};

// Keeps turning, like a wheel.
struct Spin {
    float speed = 1; // radians per second, around z
};
