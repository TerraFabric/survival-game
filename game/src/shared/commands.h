#pragma once
#include <entt/entt.hpp>
#include <glm/glm.hpp>

// What a player can ask the server for. Plain data, so it can go over a network.

// How he moves during a short time.
struct Command {
    glm::vec2 walk{0}; // the direction in the world, x and z. Its length doesn't matter, except that 0 is standing still
    bool run = false;
    bool vault = false; // starts with a jump over what is in front of him
    bool look = false;  // turns to the angle below, and walks slower without turning
    bool attack = false; // hits in that direction. Only with look
    float angle = 0;    // around y, only for look
    bool automatic = false; // walks to where his Task has to happen, so it doesn't stop the Task
    float seconds = 0;
};

const int mostUnanswered = 60; // commands that a client sends without an answer. Then it waits

// Something that takes time. The player stands still for it. When he asks for more, the server keeps a waiting list
// and does one after the other. None stops everything, and so does walking.
// It goes in steps: first he grabs what it needs, one thing after the other. If something is too far away, he walks there.
// Then he does the work. Approach is only the walking, and then his own game opens what is there. Cancel removes a blueprint.
// A client only fills in the first four, and the server puts it on the player as a component.
struct Task {
    enum Kind { None, Craft, Build, TakeApart, Read, Eat, Chop, Pick, Sleep, Light, Fuel, Treat, TakeOff, Sharpen, Repair, Wash, Deliver, Approach, Cancel, BreakGlass, Open, Move, Place } kind = None; // the last two come from an ItemAction
    int recipe = 0;                   // its number, for Craft. For Deliver, the place of a material in the list of the building, or allMaterials.
                                      // For Light, 1 to light it and 0 to put it out. For Open (a door or window), 1 to open it and 0 to close it. For Fuel, the place in the list of what it burns.
                                      // For Treat and TakeOff (a bandage), the part of the body
    static constexpr int allMaterials = -1;
    entt::entity target = entt::null; // the blueprint, building, item, lamp, tree or plant. For Treat, what helps, such as a bandage. For Craft, the station or item to walk to, or null
    int repeat = 0;                   // 1 to make it again and again until something runs out, only for Craft
    entt::entity grabbing = entt::null; // the item he takes in this step, or null during the work itself
    int count = 0;                      // how many of it, or of the target for Move
    float time = 0, seconds = 0;        // how far this step is, and how long it takes. For Chop, one hit
    int amount = 1;                     // how many of the target he needs, for Place
    int walking = 0;                    // 1 while he walks to the place. No bool, because this goes over a network
    glm::vec3 place{0};                 // where he walks
    entt::entity towards = entt::null;  // the thing he walks to, or null if it is only a place
    int waiting = 0;                    // how many tasks come after this one
};

// Places a blueprint, right away. The server rounds the position to the grid.
struct BuildAction {
    int building = 0; // the number of its type
    glm::vec2 position{0};
    int turns = 0; // quarters
    int storey = 0; // 0 is on the ground
};

// Moves an item, once. It takes time too, so the server makes a Task of it.
struct ItemAction {
    enum Kind { Put, Wear, Drop, Place, Split, Join, Read, Eat } kind;
    entt::entity item;
    entt::entity container = entt::null; // only for Put
    int count = 0; // of a stack, or 0 for all of it. Only for Put, Place and Split
    // Only for Place. The server finds the height of what is under the position.
    glm::vec3 position{0};
    float angle = 0;
};

// Changes something at once, for testing. The server only takes it from the player who runs the world. See server/debug_actions.h.
struct DebugAction {
    enum Kind {
        GiveItem, ChangeProfession, SetSkill, LearnAll, ForgetAll, SetNeed, Heal, Damage, Hurt, SetSickness, SetUnhurt, SetUnseen,
        GoTo, AddZombie, KillZombies, FinishBlueprints, SetHour, count
    } kind;
    static constexpr int all = -1;         // as what, for SetSkill and SetNeed
    static constexpr int mostItems = 1000; // at once
    int what = 0;          // the place in its list: of the item, profession, skill, need, wound, sickness or zombie
    int part = 0;          // of the body, for Hurt
    float amount = 0;      // how many, the level, or how bad. For SetUnhurt and SetUnseen, 1 is on and 0 is off
    glm::vec3 position{0}; // for GoTo and AddZombie. The server finds the height
};
