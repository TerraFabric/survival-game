#pragma once
#include "shared/items.h"
#include "shared/building.h"
#include <deque>
#include <engine/animation/animated_model.h>
#include <engine/files.h>
#include <engine/renderer/mesh.h>
#include <entt/entt.hpp>

// Gives everything in the world its shape. The rules only say "this is a fence".
class Looks {
public:
    Looks();
    // To everything that has none yet, so call it whenever something may be new.
    void add(entt::registry& registry, entt::entity ownPlayer);
    const Mesh& meshOf(BuildingId id) const { return buildings[int(id)]; }

private:
    const Mesh& meshOf(int propKind) const;
    const Mesh& meshOf(const std::string& prop) const; // by its name in the file

    AnimatedModel survivor{assetPath("survivor/survivor.glb"), 1.15f}; // with everything that can be worn, made by tools/blender/make_survivor.py
    std::unordered_map<std::string, Mesh> props; // the windmill, trees and so on, by their names in the file
    std::unordered_map<int, Mesh> leaves; // for each BuildingId with a door, the part that opens
    std::deque<Mesh> items, buildings; // in the order of ItemId and BuildingId. A deque, because a Mesh can't be moved in memory
};
