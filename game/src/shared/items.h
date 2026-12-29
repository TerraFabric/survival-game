#pragma once
#include "health.h"
#include "lamps.h"
#include "needs.h"
#include <entt/entt.hpp>
#include <glm/glm.hpp>
#include <optional>
#include <string>
#include <vector>

// The items, and the rules of what can be carried where. The types come from assets/data/items.json.

enum class Size { Small, Medium, Large, Bulky };
extern const char* const sizeNames[4];

enum class Slot { Legs, Back, Torso, Feet, Head };
extern const std::vector<std::string> slotNames;

// For something to eat or drink, or to read for fun.
struct Meal {
    enum Kind { Eat, Drink, Read } kind;
    float seconds;
    std::vector<NeedAmount> lowers; // less than 0 makes it worse
    std::string leaves; // the id of the item that is left, such as an empty bottle. Or empty
};

// For what can sharpen blades, which can also be a building.
struct Sharpening {
    float seconds;
    float slips; // the chance that he slips and damages the blade, for a beginner
};
Sharpening readSharpening(Entry entry);

// For something to repair tools with, such as tape.
struct Mending {
    int count = 1;    // how many it takes
    float gives;      // how much of the condition the first repair gives back, up to 1
    float fails;      // the chance that it doesn't work, for a beginner
    int level = 0;    // of maintenance, at least
    float experience; // in maintenance
};

// For something to fight with.
struct Weapon {
    enum Way { Swing, Chop, Strike, Stab, Shove } way; // how he moves: from the side, from above with both hands or with one, straight ahead, or with bare hands
    std::optional<SkillId> skill; // none for bare hands
    float damage;  // when it is sharp, for a beginner. A zombie has 100
    float reach;   // units, from his middle to that of what he hits
    float seconds; // of one swing
    float push;    // units, that it pushes away what he hits
};

// What all items of one type have in common.
struct ItemType {
    std::string id; // what the data files and our code call it, such as "axe"
    std::string name, category;
    float weight; // of one, in kg
    Size size;
    int inHands = 1; // only for bulky ones: how many fill the hands of someone with strength 1
    float seconds;   // to take it or put it down, without what its weight adds
    std::vector<std::string> uses; // what it can do as a tool, such as "cut wood"
    float slow = 1;                // how many times as long the work takes with it
    int durability = 0;            // how many times you can use it as a tool before it breaks. 0 if it never does
    int sharpness = 0;             // for a blade: how many uses make it blunt. 0 for everything else
    std::string head;              // the id of its head, if it has one on a handle. Then the durability is that of the handle, and the head has its own
    std::vector<std::string> repair; // the ids of what can repair it. Each of those has a Mending
    std::optional<Mending> mends;
    std::optional<Sharpening> sharpens;
    std::optional<Weapon> weapon;

    std::vector<std::string> teaches; // the ids of recipes and buildings, for something to read

    std::optional<Meal> meal; // if you can eat or drink it, or read it for fun

    std::optional<Treatment> treatment; // if it helps against wounds

    std::optional<LampType> light; // if it can burn or shine

    std::optional<Slot> wear; // where, if you can wear it
    std::optional<Garment> garment; // for clothes: what they cover, and which wounds they stop
    float holds = 0;          // kg. 0 if nothing can go inside
    bool isContainer() const { return holds > 0 || wear; } // what is worn is always one, even if nothing fits in it
    Size largestInside = Size::Small;
    bool stacks() const { return !isContainer() && !light && !durability; } // the others are all different: in what is inside, how long they still burn, or how worn they are

    // How it looks. Only the client uses this, but a new item should be complete with one entry in the file.
    std::string sprite;            // for the interface: the name of a picture in assets/ui/notebook.json
    float grip = 0;                // where a hand holds it, along x
};

// The place of a type in the list, which is all that has to be stored or sent.
enum class ItemId : int {};

void loadItems(); // before anything else here. Throws if there is a mistake in the file
void readHolds(Entry& entry, float& weight, Size& largest); // the "holds" of an entry: what fits inside
int itemTypeCount();
const ItemType& typeOf(ItemId id);
ItemId findItem(const std::string& id); // throws if there is no such type

// --- Components. An item lies on the ground when it has a Transform, and is inside a Container when it doesn't.

struct Item {
    ItemId id;
    int count = 1;
    const ItemType& type() const { return typeOf(id); }
};

// Holds items. A backpack is an Item and a Container, so what is in it stays in it.
struct Container {
    std::string name;
    float maxWeight;
    Size largest;       // bigger items don't go in
    bool hands = false; // bulky items also need free hands
    std::vector<entt::entity> items{};
};

// On every item that breaks after some time, such as an axe.
struct Durability {
    int left;  // how many times it can still be used
    int sharp; // for a blade: how many uses until it is completely blunt
    int repaired = 0; // how many times
    int head = 0;     // for a head on a handle: how many times that can still wear. 0 if it never does
};

struct Wearable {
    Slot slot; // you can wear one thing in each
};

// Someone who can carry things.
struct Carrier {
    float strength = 1;                  // raises both limits, and how many bulky items the hands hold
    float fitness = 1;                   // lowers both limits when he is hungry, see needs.h. It leaves the hands alone, or he could no longer hold a log
    std::vector<entt::entity> containers{}; // the hands, and everything worn

    float comfortable() const { return 15 * strength * fitness; } // kg. With more, you are slow and can't run
    float most() const { return 30 * strength * fitness; }        // you can't take more than this
};

// --- Questions

const float reach = 1.8f; // units, of the hands
float standingHeight(const entt::registry& registry, entt::entity thing); // where someone has to stand to reach it. For a roof, that is a storey below it

std::string nameOf(const Item& item); // with the count
float sharpnessOf(const entt::registry& registry, entt::entity item); // from 0, blunt, to 1. Also 1 for what is no blade
std::vector<std::string> conditionTexts(const entt::registry& registry, entt::entity item); // such as "Condition: 80%". None for what never breaks
bool isInReach(const entt::registry& registry, entt::entity carrier, entt::entity thing); // of the hands. Measured to its closest side, if it has a Collider
bool canOpen(const entt::registry& registry, entt::entity carrier, entt::entity container); // worn, or on the ground in reach
bool canReach(const entt::registry& registry, entt::entity carrier, entt::entity item); // the same, or inside one of those
entt::entity lyingThing(const entt::registry& registry, entt::entity item); // the item, or what it is in, that stands or lies in the world. Null if someone carries it
bool isCarried(const entt::registry& registry, entt::entity carrier, entt::entity item); // held, worn, or in something worn
float weightOf(const entt::registry& registry, entt::entity item); // with everything inside
float weightInside(const entt::registry& registry, entt::entity container);
float carriedWeight(const entt::registry& registry, entt::entity carrier);
float burden(const entt::registry& registry, entt::entity carrier); // 0 up to the comfortable weight, 1 at the most

// How many of an item can go somewhere, and why not all of them.
struct Room {
    int count;
    std::string problem{}; // empty if they all fit
};
Room roomInside(const entt::registry& registry, entt::entity carrier, entt::entity item, entt::entity container);
std::vector<entt::entity> sameBeside(const entt::registry& registry, entt::entity item); // the other stacks of it in the same container
entt::entity wornOn(const entt::registry& registry, entt::entity carrier, Slot slot); // null if there is nothing
Room roomToWear(const entt::registry& registry, entt::entity carrier, entt::entity item);

// --- Actions

// Nowhere yet, put it somewhere right after. It can be worn and hold things if its type says so.
entt::entity addItem(entt::registry& registry, ItemId id, int count);
// The same, but some things don't stack, so each of those is an item of its own.
std::vector<entt::entity> addItems(entt::registry& registry, ItemId id, int count);
void putInside(entt::registry& registry, entt::entity carrier, entt::entity item, entt::entity container); // as many as there is room for
void wear(entt::registry& registry, entt::entity carrier, entt::entity item); // what he wore there comes off, with everything in it, and is stored
void putOnGround(entt::registry& registry, entt::entity item, glm::vec3 position, float angle = 0);
void drop(entt::registry& registry, entt::entity carrier, entt::entity item); // on the ground, next to him
void store(entt::registry& registry, entt::entity carrier, entt::entity item); // in what he carries, and drops what doesn't fit
void splitStack(entt::registry& registry, entt::entity carrier, entt::entity item, int count); // this many become a stack of their own, right below it
void joinStacks(entt::registry& registry, entt::entity item); // with the stacks beside it
void destroyWithContents(entt::registry& registry, entt::entity entity); // a thing, a zombie or a body, with everything in it
void removeSome(entt::registry& registry, entt::entity item, int count); // they are gone, and with the last one the item too
