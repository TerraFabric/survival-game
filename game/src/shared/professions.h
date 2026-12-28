#pragma once
#include "skills.h"
#include <optional>

// What a survivor did before the virus. It only gives a head start in some skills, and locks nothing.
// The list comes from assets/data/professions.json.

struct ProfessionType {
    struct Start {
        SkillId skill;
        int level;
    };
    std::string id, name, about;
    std::vector<Start> skills; // where he starts. All others are at 0
};

// The place of a profession in the list.
enum class ProfessionId : int {};

void loadProfessions(); // after the skills. Throws if there is a mistake in the file
int professionCount();
const ProfessionType& typeOf(ProfessionId id);

// On every player. Until he has chosen one, he only waits.
struct Profession {
    std::optional<ProfessionId> id;
};

// Gives him the skills of it, and what he knows with those levels. A level that is already higher stays.
void startAs(entt::registry& registry, entt::entity player, ProfessionId id);
