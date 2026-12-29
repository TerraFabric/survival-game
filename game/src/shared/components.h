#pragma once
#include <glm/glm.hpp>
#include <string>

// What the rules know about the world. How it looks is up to the client, so nothing here is about drawing.
// Transform comes from the engine.

constexpr float mapSize = 20480;        // units, around the middle of the world. Only a part of it is in memory, see squares.h
constexpr float tickSeconds = 1 / 20.0f; // the server moves the world forward in steps of this long

// Something that belongs to the map and can't be built. The client picks a shape for each kind.
struct Prop {
    enum Kind { Windmill, Stump, DarkBush } kind;
};

struct Player {
    std::string name{};
    int number = 0; // everyone in this game has another one, and keeps it when he leaves and comes back
    float walkSpeed = 2; // units per second. Skills make the next two faster, see movePlayer
    float runSpeed = 4;
    float lookSpeed = 1.1f; // while he looks around
    // What he is doing, filled in by movePlayer.
    float speed = 0;
    bool running = false;
    bool dead = false; // waits until he starts again. His body is a Corpse
};

// The body of a player or zombie that died. It is also a Container, with everything it had. What it wore is in there too, and it shows that while it is.
struct Corpse {};

// Can be jumped over from the front and the back (its z sides). It needs a box Collider.
struct Vaultable {};

// On something that is jumping over a Vaultable right now, and removed when it lands.
struct Vault {
    glm::vec3 from, to;
    float time = 0; // seconds since the start
    bool low = false; // something is above it, as in a window, so he climbs through instead of jumping over
};
