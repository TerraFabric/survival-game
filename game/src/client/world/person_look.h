#pragma once
#include "shared/appearance.h"
#include "shared/clothes.h"
#include <engine/animation/animated_model.h>
#include <entt/entt.hpp>
#include <vector>

// What a person looks like: the parts of the survivor model that belong to his looks and clothes, with their colors and stains.

struct WornPiece {
    ItemId id;
    Clothing stains;
};
WornPiece wornPiece(const entt::registry& registry, entt::entity item);

std::vector<ShownPart> personParts(const AnimatedModel& survivor, const Appearance& look, const std::vector<WornPiece>& clothes, bool isZombie);

// On our own player while he chooses who he is: he shows this, and not what the server knows.
struct TryOn {
    Appearance look;
    std::vector<WornPiece> clothes;
    float angle = 0;  // that he is drawn at
    float at = 0.5f;  // where he stands on the screen, from 0 at the left side to 1
};
