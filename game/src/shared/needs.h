#pragma once
#include "skills.h"
#include <entt/entt.hpp>
#include <optional>
#include <string>
#include <vector>

// Hunger, tiredness, mood and so on. Each goes from 0, which is fine, to 100. With more of it, the player reaches levels that make
// him weaker. What there is, how fast it grows and what it does comes from assets/data/needs.json, and what helps
// against it from the "eat" and "drink" of an item. The code knows none of them by name.

class Entry;

const float mostNeed = 100;

// The place of a need in the list.
enum class NeedId : int {};

struct NeedAmount {
    NeedId need;
    float amount;
};

// What a need can make worse. Each is the part that is left, so 0.8 is a fifth less.
// Running comes on top of walking, and with 0 he can't run at all.
enum class Effect { Walking, Running, Carrying, Working, Seeing };
const int effectCount = 5;
extern const char* const effectNames[effectCount]; // in the data files

// What a player is doing or where he is, because that changes his needs. Each goes from 0, not at all, to 1.
struct Situation {
    enum Kind { Running, Heavy, Working, Busy, Idle, Sleeping, Dark, Fighting, Danger, count }; // Heavy: walks with too much. Working: something hard, such as chopping. Danger: a zombie is after him
    float now[count] = {};
};

struct NeedType {
    struct Level {
        float from;  // it starts here
        float until; // it only ends below this, so he doesn't go back and forth between two levels
        std::string name;
        std::vector<std::string> about; // lines for the interface
        float left[effectCount] = {1, 1, 1, 1, 1};
        std::vector<NeedAmount> adds; // to other needs, per minute
        float health = 0;             // per minute, less than 0 costs some
    };
    std::string id, name;
    // Some don't grow, but show how his body is doing, see health.h.
    enum Measure { Nothing, Harm, Bleeding, Pain, Fever, Nausea } measures = Nothing;
    std::optional<NeedId> easedBy; // then this other need is taken away from it, such as painkillers
    float perMinute = 0; // how much it grows by itself. Less than 0 if it gets better by itself
    float when[Situation::count] = {}; // and in these situations as well, per minute
    // A skill can help against it, such as fitness against exertion. At its highest level, it grows and shrinks this many times as fast.
    std::optional<SkillId> skill;
    float growing = 1, shrinking = 1;
    std::string sprite;    // of its sign on the screen: the name of a picture in assets/ui/notebook.json
    std::vector<Level> levels;     // the worst one last. Without any, he never notices it
};

void loadNeeds(); // after the skills, and before the items. Throws if there is a mistake in the file
int needCount();
const NeedType& typeOf(NeedId id);
NeedId tirednessNeed(); // sleeping needs it, so this one has to be in the file
std::vector<NeedAmount> readAmounts(Entry& entry, const std::string& name); // such as { "hunger": 40 }

// On every player on the server. A client only has its own.
struct Condition {
    std::vector<float> needs = std::vector<float>(needCount()); // in the order of NeedId
    std::vector<int> levels = std::vector<int>(needCount(), -1); // of each: the place in its levels, or -1 if he feels fine
};

float partLeft(const entt::registry& registry, entt::entity player, Effect effect); // of all his needs together. 1 if nothing is wrong
void applyCondition(entt::registry& registry, entt::entity player); // decides how much he can carry
bool passTime(entt::registry& registry, entt::entity player, const Situation& situation, float seconds); // true if he reached another level of something

void consume(entt::registry& registry, entt::entity player, entt::entity item); // eats or drinks one of it, or reads it
