#pragma once
#include "data_file.h"
#include "items.h"
#include "skills.h"
#include <entt/entt.hpp>
#include <optional>
#include <string>
#include <vector>

// What a recipe and a building have in common: making it takes materials, tools, skill and time.

struct Work {
    std::string id, name, category;

    // How a player learns that it can be made. Only the last two can go together, then either is enough.
    // With none of them nobody can make it, such as a building that is only there in a new world.
    struct Learn {
        bool fromStart = false;
        int level = 0; // of its skill, 0 if a level doesn't teach it
        bool reading = false;
        bool isPossible() const { return fromStart || level > 0 || reading; }
    } learn;

    struct Part {
        ItemId item;
        int count;
    };
    std::vector<Part> materials;    // are used up
    std::vector<std::string> tools; // are not. Each is one of the "uses" of an item, so any item with it will do
    std::optional<SkillId> skill;
    int level = 0;        // of the skill, at least
    float experience = 0; // for the skill, when it is finished
    float seconds = 0;
    std::vector<Accident> accidents; // each time it is done
};

extern const std::string sharpeningBlades; // the use of an item, such as a stone

// These read a part of an entry in a data file.
void readWork(Entry& entry, const std::string& materialsName, Work& work);
SkillId readSkill(Entry& entry);                  // its "skill"
std::vector<Work::Part> readParts(Entry& entry, const std::string& name); // such as { "plank": 1, "nails": 6 }. Empty if it isn't there

// --- Questions

// What can be used: everything carried, on the ground in reach, or inside a container in reach.
// Not what the player wears, and no bags that still have something in them.
std::vector<entt::entity> usableItems(const entt::registry& registry, entt::entity player);
int countOf(const entt::registry& registry, const std::vector<entt::entity>& usable, ItemId id);
bool hasTool(const entt::registry& registry, const std::vector<entt::entity>& usable, const std::string& use);
bool hasTools(const entt::registry& registry, const std::vector<entt::entity>& usable, const Work& work); // all of them
// How many times as long the work takes with this tool. A blunt blade takes twice as long as a sharp one.
float slownessWith(const entt::registry& registry, entt::entity tool);
// The one that works fastest, or null.
entt::entity bestTool(const entt::registry& registry, const std::vector<entt::entity>& usable, const std::string& use);
// How many times as long it takes with the tools in his hands.
float slownessOf(const entt::registry& registry, entt::entity player, const std::vector<std::string>& tools);
// Why he can't sharpen this item, or an empty text if he can.
std::string sharpenProblem(const entt::registry& registry, entt::entity player, const std::vector<entt::entity>& usable, entt::entity item);
bool hasLevel(const entt::registry& registry, entt::entity player, const Work& work);

// --- Actions

void sharpen(entt::registry& registry, entt::entity blade); // completely
// Takes up to this many, and returns how many there were.
int useUp(entt::registry& registry, const std::vector<entt::entity>& usable, ItemId id, int count);
