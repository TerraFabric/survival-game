#pragma once
#include <entt/entt.hpp>
#include <glm/glm.hpp>
#include <string>
#include <vector>

// The items, and the rules of what can be carried where. How they look is up to the client.

enum class Size { Small, Medium, Large, Bulky };
extern const char* const sizeNames[4];

// A number for each type, which is all that has to be stored or sent.
enum class ItemId { Log, Plank, Nails, Food, Hammer, Axe, Jeans, Backpack, Count };

// What all items of one type have in common.
struct ItemType {
    std::string name, category;
    float weight; // of one, in kg
    Size size;
    int inHands = 1; // only for bulky ones: how many fill the hands of someone with strength 1
};

const ItemType& typeOf(ItemId id); // the list is in items.cpp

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

enum class Slot { Legs, Back };
struct Wearable {
    Slot slot; // you can wear one thing in each
};

// Someone who can carry things.
struct Carrier {
    float strength = 1;                  // raises both limits, and how many bulky items the hands hold
    std::vector<entt::entity> containers{}; // the hands, and everything worn

    float comfortable() const { return 15 * strength; } // kg. With more, you are slow and can't run
    float most() const { return 30 * strength; }        // you can't take more than this
};

// --- Questions

std::string nameOf(const Item& item); // with the count
bool isInReach(const entt::registry& registry, entt::entity carrier, entt::entity thing); // of the hands. It needs a Transform
bool canOpen(const entt::registry& registry, entt::entity carrier, entt::entity container); // worn, or on the ground in reach
bool canReach(const entt::registry& registry, entt::entity carrier, entt::entity item); // the same, or inside one of those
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
Room roomToWear(const entt::registry& registry, entt::entity carrier, entt::entity item);

// --- Actions

entt::entity addItem(entt::registry& registry, ItemId id, int count); // nowhere yet, put it somewhere right after
// These two move as many as there is room for.
void putInside(entt::registry& registry, entt::entity carrier, entt::entity item, entt::entity container);
void wear(entt::registry& registry, entt::entity carrier, entt::entity item);
void putOnGround(entt::registry& registry, entt::entity item, glm::vec3 position, float angle = 0);
