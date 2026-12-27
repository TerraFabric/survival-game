#pragma once
#include <entt/entt.hpp>
#include <string>
#include <vector>

// Hunger, thirst and mood. Each goes from 0, which is fine, to 100. With more of it, the player reaches levels that make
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
enum class Effect { Walking, Carrying, Working };
const int effectCount = 3;

struct NeedType {
    struct Level {
        float from; // it starts here, and ends where the next one starts
        std::string name;
        std::vector<std::string> about; // lines for the interface
        float left[effectCount] = {1, 1, 1};
        std::vector<NeedAmount> adds; // to other needs, per minute
    };
    std::string id, name;
    float perMinute; // how much it grows by itself. Less than 0 if it gets better by itself
    std::string sprite;    // of its sign on the screen: the name of a picture in assets/ui/notebook.json
    std::vector<Level> levels;     // the worst one last
};

void loadNeeds(); // before the items. Throws if there is a mistake in the file
int needCount();
const NeedType& typeOf(NeedId id);
std::vector<NeedAmount> readAmounts(Entry& entry, const std::string& name); // such as { "hunger": 40 }

// On every player on the server. A client only has its own.
struct Condition {
    std::vector<float> needs = std::vector<float>(needCount()); // in the order of NeedId
};

int needLevel(NeedId id, float value); // the place in its levels, or -1 if he feels fine
float partLeft(const entt::registry& registry, entt::entity player, Effect effect); // of all his needs together. 1 if nothing is wrong
void applyCondition(entt::registry& registry, entt::entity player); // decides how much he can carry
bool passTime(entt::registry& registry, entt::entity player, float seconds); // true if he reached another level of something

void consume(entt::registry& registry, entt::entity player, entt::entity item); // eats or drinks one of it
