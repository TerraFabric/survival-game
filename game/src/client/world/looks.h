#pragma once
#include "shared/items.h"
#include "shared/building.h"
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
    const Mesh& meshOf(BuildingId id) const { return buildings[int(id)]; }

private:
    const Mesh& meshOf(int propKind) const;
    void dress(entt::registry& registry); // shows what the players wear and hold

    AnimatedModel survivor{assetPath("survivor/survivor.glb"), 1.15f}; // with everything that can be worn, made by tools/blender/make_survivor.py
    Mesh windmill, wheel, tree, stump, bush, darkBush;
    std::deque<Mesh> items, buildings; // in the order of ItemId and BuildingId. A deque, because a Mesh can't be moved in memory
};
