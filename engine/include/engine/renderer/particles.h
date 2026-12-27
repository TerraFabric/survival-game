#pragma once
#include "engine/renderer/wind.h"
#include <glm/glm.hpp>
#include <random>
#include <vector>

// Many small things that start together, such as the leaves that a hit shakes out of a tree.
// Every "spread" is how far a particle can differ from the value before it, to both sides.
struct Burst {
    int count = 10;
    glm::vec3 position{0}, positionSpread{0};
    glm::vec3 velocity{0}, velocitySpread{0}; // units per second
    glm::vec4 color{1};                       // the last number is how solid it looks
    float shades = 0.15f;                     // how much lighter or darker each can be
    glm::vec2 size{2};                        // whole pixels
    float seconds = 1;                        // until it is gone
    float secondsSpread = 0.25f;              // more or less for each, as a part of that

    float gravity = 0; // units per second, for each second. It lies still when it reaches the ground
    float drag = 0;    // how quickly the air slows it down. Without it, the next two do nothing
    float wind = 0;    // 1 is carried along as fast as the air
    float flutter = 0; // from side to side like a leaf, in units per second
    float fadeIn = 0;  // seconds. All of them fade out at the end
    bool glows = false; // such as a flame: as bright at night as in the day
};

// Small colored squares that move by themselves. They are only for the eye: nothing can touch them.
class Particles {
public:
    void add(const Burst& burst);
    void update(float seconds, const Wind& wind);

private:
    friend class Renderer;
    struct Particle {
        glm::vec3 position, velocity;
        glm::vec4 color;
        glm::vec2 size;
        float gravity, drag, wind, flutter, fadeIn;
        bool glows;
        float phase;       // so they don't all flutter at the same moment
        float age, seconds;
        float solid = 1;   // from the fading
    };
    std::vector<Particle> list;
    std::minstd_rand random;
};
