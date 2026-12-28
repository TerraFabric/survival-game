#pragma once
#include "shared/appearance.h"
#include "shared/clothes.h"
#include "shared/health.h"
#include "shared/items.h"
#include "shared/knowledge.h"
#include "shared/lamps.h"
#include "shared/needs.h"
#include "shared/professions.h"
#include "shared/skills.h"
#include <engine/scene/components.h>
#include <entt/entt.hpp>
#include <glm/glm.hpp>
#include <optional>
#include <string>
#include <vector>

// Everything about a player that stays when he leaves. Plain data without entities, so it can also go into a file, see saved_world.h.
// What he built or placed is not in here: that is part of the world, and knows him by his number.

struct SavedItem {
    std::string id; // of its type
    int count = 1;
    std::vector<SavedItem> inside{}; // for a bag
    std::optional<Lamp> lamp{};      // for a torch and the like
    std::optional<Durability> durability{}; // for a tool
    std::optional<Clothing> clothing{};     // for clothes
};

struct SavedPlayer {
    int number = 0; // always the same for him, and unlike his ID, everyone may know it
    std::string name;
    glm::vec3 position{0};
    float angle = 0;
    std::vector<SavedItem> hands, worn;
    Profession profession; // none until he has chosen
    Appearance look;
    Skills skills;
    Known known;
    Condition condition; // these two stay the same while he is away
    Health health;
};

SavedItem saveItem(const entt::registry& registry, entt::entity item);
entt::entity restoreItem(entt::registry& registry, const SavedItem& saved); // nowhere yet

SavedPlayer newPlayer(int number); // with what everyone starts with
SavedPlayer savePlayer(const entt::registry& registry, entt::entity player);
void removePlayer(entt::registry& registry, entt::entity player); // with all he carries

// Back at his place, or at the nearest free one if something was built there.
entt::entity restorePlayer(entt::registry& registry, const SavedPlayer& saved);

// Everything he has goes into a body that lies where he is. He has nothing left, not even clothes.
entt::entity leaveBody(entt::registry& registry, entt::entity player);
entt::entity addCorpse(entt::registry& registry, const Transform& place, const std::string& name, const Appearance& look, const std::vector<entt::entity>& items);

// After he died, he is someone new with the same number. He can choose another name.
void startAgain(entt::registry& registry, entt::entity player);
