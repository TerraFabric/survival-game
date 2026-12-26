#pragma once

// Components that only this game needs. Transform and Sprite come from the engine.

struct Player {
    float speed = 4; // units per second
};

// Keeps turning, like a wheel.
struct Spin {
    float speed = 1; // radians per second, around z
};
