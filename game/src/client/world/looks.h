#pragma once
#include "shared/items.h"
#include "shared/stations.h"
#include <deque>
#include <engine/animation/animated_model.h>
#include <engine/files.h>
#include <engine/renderer/mesh.h>
#include <entt/entt.hpp>

// Keeps turning, like a wheel.
struct Spin {
    float speed = 1; // radians per second, around z
};

// Gives everything in the world its shape. The rules only say "this is a fence".
class Looks {
public:
    Looks();
    // To everything that has none yet, so call it whenever something may be new.
    void add(entt::registry& registry, entt::entity ownPlayer);

private:
    const Mesh& meshOf(int propKind) const;

    AnimatedModel matt{assetPath("matt/matt.glb"), 1.3f}; // about 30 pixels tall
    Mesh windmill, wheel, fence, tree, bush, darkBush, crate;
    std::deque<Mesh> items, stations; // in the order of ItemId and StationId. A deque, because a Mesh can't be moved in memory
};
