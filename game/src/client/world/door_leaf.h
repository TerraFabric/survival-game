#pragma once
#include <engine/scene/behavior.h>

class Mesh;

// On a door or window that someone knocks on.
struct Shaking {
    float left = 0.3f; // seconds
};

// On a building with a door or a window that opens: shows the part that opens, and turns it.
class DoorLeaf : public Behavior {
public:
    explicit DoorLeaf(const Mesh& mesh) : mesh(mesh) {}

private:
    void start() override;
    void update(float seconds) override;

    const Mesh& mesh;
    entt::entity leaf = entt::null; // only here to be seen, the rules don't know it
    float angle = 0;                // how far it is open
};
