#pragma once
#include "work.h"
#include <glm/glm.hpp>
#include <optional>

// Trees and how they are chopped, in hits. The types come from assets/data/trees.json, and the model of each has its id as its name.

struct TreeType {
    std::string id, name;
    std::vector<std::string> tools; // each is one of the "uses" of an item
    int hits;                       // until it falls
    float seconds;                  // for one hit, at level 0 of the skill
    std::vector<Work::Part> drops;
    std::optional<glm::vec3> leafColor; // of the ones that fly around. A dead tree has none

    SkillId skill;
    float hitExperience, felledExperience;

    // A second skill that gets better with each hit, but only below this level.
    std::optional<SkillId> alsoTrains;
    float alsoExperience = 0;
    int alsoBelow = 0;

    std::vector<Accident> accidents; // with each hit
    // For who stands where it falls
    float length = 0;
    std::vector<Accident> crushes;
};

// The place of a type in the list.
enum class TreeId : int {};

void loadTrees(); // after the items and skills. Throws if there is a mistake in the file
int treeTypeCount();
const TreeType& typeOf(TreeId id);
TreeId findTree(const std::string& id); // throws if there is no such type

// A component. When it is felled, it falls for a moment, and then it is gone.
struct Tree {
    TreeId id;
    int hits = 0;         // so far, by everyone together
    float direction = 0;  // away from who hit it last: the angle around y, as for players
    bool falling = false;
};

const float fallSeconds = 1.6f;

std::string chopProblem(const entt::registry& registry, entt::entity player, const std::vector<entt::entity>& usable, entt::entity tree); // empty if he can
float chopSeconds(const entt::registry& registry, entt::entity player, const TreeType& type);     // for one hit of his
