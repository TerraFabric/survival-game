#pragma once
#include "engine/renderer/particles.h"
#include <entt/entt.hpp>
#include <memory>
#include <utility>
#include <vector>

// A component with its own logic, for one special thing such as a windmill or a campfire. Make a class of it:
//
//     class Campfire : public Behavior {
//         void update(float seconds) override { ... }
//     };
//     addBehavior<Campfire>(registry, entity);
//
// Things that exist in large numbers are better off as plain data with one function that goes over all of them. Each behavior
// is an object somewhere else in memory, and that is slow to go through.
class Behavior {
public:
    virtual ~Behavior() = default;

protected:
    virtual void start() {} // once, before the first update
    virtual void update(float seconds) = 0; // every frame. It may create entities, but not destroy its own

    // Another component of the same entity. Don't keep the reference, because components move in memory.
    template <typename T> T& get() { return world->get<T>(self); }
    entt::registry& registry() { return *world; }
    entt::entity entity() const { return self; }
    Particles& particles() { return *air; }

private:
    friend void updateBehaviors(entt::registry& registry, Particles& particles, float seconds);
    entt::registry* world = nullptr;
    Particles* air = nullptr;
    entt::entity self = entt::null;
    bool started = false;
};

// All the behaviors of an entity. They end together with it.
struct Behaviors {
    Behaviors() = default;
    Behaviors(Behaviors&&) = default; // it can be moved but not copied, and EnTT has to know that
    Behaviors& operator=(Behaviors&&) = default;

    std::vector<std::unique_ptr<Behavior>> list;
};

// The arguments go to the constructor of T.
template <typename T, typename... Arguments>
void addBehavior(entt::registry& registry, entt::entity entity, Arguments&&... arguments) {
    registry.get_or_emplace<Behaviors>(entity).list.push_back(std::make_unique<T>(std::forward<Arguments>(arguments)...));
}

void updateBehaviors(entt::registry& registry, Particles& particles, float seconds); // the scene calls this every frame
