#pragma once
#include "items.h"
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
    std::vector<ItemId> wears; // his clothes at the start
};

// The place of a profession in the list.
enum class ProfessionId : int {};

void loadProfessions(); // after the skills and items. Throws if there is a mistake in the file
int professionCount();
const ProfessionType& typeOf(ProfessionId id);

// On every player. Until he has chosen one, he only waits.
struct Profession {
    std::optional<ProfessionId> id;
};

// Gives him the skills of it, what he knows with those levels, and its clothes. A level that is already higher stays, and so does what he wears.
void startAs(entt::registry& registry, entt::entity player, ProfessionId id);
