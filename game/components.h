#pragma once

// Components that only this game needs. Transform and Sprite come from the engine.

struct Player {
    float speed = 2;           // units per second
    float walkClipSpeed = 1.6f; // how fast the Walk clip goes by itself. Other speeds play it faster or slower
};

// Keeps turning, like a wheel.
struct Spin {
    float speed = 1; // radians per second, around z
};
