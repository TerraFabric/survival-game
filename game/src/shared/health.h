#pragma once
#include "needs.h"
#include "skills.h"
#include <entt/entt.hpp>
#include <glm/glm.hpp>
#include <optional>
#include <string>
#include <vector>

// The body of a player: its parts, the wounds on them, and what helps. The parts come from assets/data/body.json and the
// wounds from assets/data/wounds.json. What can hurt someone is in the "accidents" of trees, plants, recipes and buildings.
// What wounds do to him, such as pain, reaches him through the needs that measure his health: see needs.json.

class Entry;
struct ItemType;

const float mostHealth = 100;

// The places in the lists.
enum class PartId : int {};
enum class WoundId : int {};

struct PartType {
    std::string id, name;
    float vital;                   // how much of a wound here is taken from his whole health, from 0 to 1
    float lowers[effectCount] = {}; // how much of each he loses when this part is ruined, from 0 to 1
    std::string sprite;            // for the interface, and where it goes in the picture of the body
    glm::ivec2 at{0}, size{0};
};

struct WoundType {
    enum Care { None, Stitches, Splint } needs = None; // without it, it hardly heals
    std::string id, name;
    float harm;        // to its part, from 0 to 100
    float pain;        // the same
    float bleeds = 0;  // health per minute, while it is open and new
    float infects = 0; // minutes until dirt gets it infected, when nothing covers it. 0 if the skin is whole
    float heals;       // minutes, when it is taken care of
    bool isOpen() const { return infects > 0; }
};

// Something that goes wrong sometimes.
struct Accident {
    WoundId wound;
    float chance; // from 0 to 1
    std::vector<PartId> parts; // one of these
};

// What an item can do for a wound.
struct Treatment {
    enum Kind { Bandage, Disinfect, Stitch, Splint } kind;
    float seconds;
    float minutes = 0;  // how long a bandage stays clean
    std::string leaves; // the id of the item that is left, such as a dirty rag. Or empty
    SkillId skill;
    float experience;
};
extern const char* const treatmentNames[4]; // for the interface

void loadHealth(); // after the needs and skills. Throws if there is a mistake in the files
int partCount();
int woundTypeCount();
const PartType& typeOf(PartId id);
const WoundType& typeOf(WoundId id);
PartId findPart(const std::string& id); // these two throw if there is none
WoundId findWound(const std::string& id);
std::vector<Accident> readAccidents(Entry& entry, const std::string& name); // empty if it isn't there
Treatment readTreatment(Entry entry);

// --- On every player on the server. A client only has its own.

struct Wound {
    WoundId id;
    PartId part;
    float left = 1;      // it heals from 1 to 0
    float dirt = 0;      // at 1, it gets infected
    float infection = 0; // from 0 to 1
    bool cared = false;  // it got the stitches or the splint that it needs
};

struct Health {
    struct Cover {
        int item = -1;   // the bandage: its ItemId, or -1 for none
        float clean = 0; // for so many minutes
    };
    float whole = mostHealth; // at 0 he dies
    float lived = 0;          // seconds
    int hits = 0;             // how many wounds he ever got. The newest one is the last in the list
    std::vector<Wound> wounds;
    std::vector<Cover> covers = std::vector<Cover>(partCount()); // in the order of PartId
    float left[effectCount] = {1, 1, 1, 1, 1}; // of what he can do, because of his wounds. In steps, so both sides walk equally fast
};

float healthOf(const Health& health, PartId part); // from 0 to 100
float bleeding(const Health& health, const Wound& wound); // health per minute
std::string woundText(const Health& health, const Wound& wound); // such as "Cut, bleeding"
float measure(const Health& health, NeedType::Measure what); // from 0 to 100

void addWound(entt::registry& registry, entt::entity player, WoundId wound, PartId part);
bool passHealth(entt::registry& registry, entt::entity player, float seconds); // true if he can do more or less than before

// Why not, or an empty text. The item doesn't matter here, only what it can do.
std::string treatProblem(const entt::registry& registry, entt::entity player, const Treatment& treatment, PartId part);
float treatSeconds(const entt::registry& registry, entt::entity player, const Treatment& treatment);
void treat(entt::registry& registry, entt::entity player, entt::entity item, PartId part); // uses up one of it
void takeOffBandage(entt::registry& registry, entt::entity player, PartId part);
