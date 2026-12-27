#pragma once
#include "client/ui/icons.h"
#include <engine/renderer/mesh.h>
#include <entt/entt.hpp>
#include <string>
#include <vector>

// The rules of what can be carried where. The screen that shows it is in inventory_screen.h.

enum class Size { Small, Medium, Large, Bulky };
extern const char* const sizeNames[4];

// What all items of one kind have in common.
struct ItemType {
    std::string name, category;
    Icon icon;
    float weight; // of one, in kg
    Size size;
    Mesh mesh;
    int inHands = 1; // only for bulky ones: how many fill the hands of someone with strength 1
};

// The list of all types.
struct ItemTypes {
    ItemTypes();
    ItemType log, plank, nails, food, hammer, axe, jeans, backpack;
};

// --- Components. An item lies on the ground when it has a Transform, and is inside a Container when it doesn't.

struct Item {
    const ItemType* type;
    int count = 1;
};

// Holds items. A backpack is an Item and a Container, so what is in it stays in it.
struct Container {
    std::string name;
    float maxWeight;
    Size largest;       // bigger items don't go in
    Icon icon;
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

// --- Actions. The first two move as many as there is room for.

void putInside(entt::registry& registry, entt::entity carrier, entt::entity item, entt::entity container);
void wear(entt::registry& registry, entt::entity carrier, entt::entity item);
void putOnGround(entt::registry& registry, entt::entity item, glm::vec3 position, float angle = 0);
