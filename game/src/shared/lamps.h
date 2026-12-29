#pragma once
#include "data_file.h"
#include <entt/entt.hpp>
#include <glm/glm.hpp>
#include <string>
#include <vector>

// Everything that gives light: a torch, a lantern, a campfire, a furnace that always glows, and a street lamp.
// It is the "light" of an item or a building in its data file.

struct LampType {
    glm::vec3 color{1};
    float radius = 0;  // units
    glm::vec3 at{0};   // where the light comes from, in the space of its model
    float minutes = 0; // how long it burns when it is full. 0 if it needs no fuel, and always burns
    bool atNight = false; // it goes on by itself when it gets dark, and off in the morning. Only without minutes

    struct Fuel {
        std::string item; // its id
        float minutes;    // that one of it adds
    };
    std::vector<Fuel> fuels; // if there are none, it is gone when it has burned up
    std::string leaves;      // the id of what is left of a fuel, such as the bottle of the oil. Or empty

    // How it looks
    float fire = 0;     // how wide its open flames are, in units. 0 if it has none
    bool hangs = false; // from the hand, by its top
};

LampType readLamp(Entry entry);
void checkLamp(const LampType& type); // when the items are loaded. Throws if it asks for one that doesn't exist

// On every item and building with a light, except blueprints.
struct Lamp {
    float left = 0; // seconds that it can still burn
    bool on = false;
};
Lamp newLamp(const LampType& type); // full, and out unless it always burns

// --- Questions

const LampType* lampTypeOf(const entt::registry& registry, entt::entity thing); // null if it gives no light
std::string lampText(const entt::registry& registry, entt::entity thing); // such as "Burns, 12 minutes left". Empty for what always burns

// Why he can't light it or put it out, or add this fuel: its place in the list of the type. Empty if he can.
std::string lightProblem(const entt::registry& registry, entt::entity player, const std::vector<entt::entity>& usable, entt::entity lamp, bool on);
std::string fuelProblem(const entt::registry& registry, entt::entity player, const std::vector<entt::entity>& usable, entt::entity lamp, int fuel);

// A lamp that burns and stands or lies in the world, or is in someone's hands.
struct Burning {
    entt::entity lamp;
    entt::entity holder; // or null
    glm::vec3 position;  // of the light. Only about right when someone holds it
};
std::vector<Burning> burningLamps(const entt::registry& registry);
float lightAt(const entt::registry& registry, glm::vec3 position); // from all of them: 0 is none, 1 is as bright as day

// --- Actions

void setLight(entt::registry& registry, entt::entity player, entt::entity lamp, bool on); // lighting uses up a match, unless there is a flame in reach
void addFuel(entt::registry& registry, entt::entity player, entt::entity lamp, int fuel); // from what he carries
void switchLamps(entt::registry& registry, float hour); // the ones that go on at night. The server and the client both do it, so nobody has to tell
bool burnLamps(entt::registry& registry, float seconds); // the server does it every tick. True if one went out
