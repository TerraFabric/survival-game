#pragma once
#include "engine/platform/input.h"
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
    // They may create entities, but not destroy their own.
    virtual void start() {}            // once, before the first update
    virtual void update(float) {}      // every frame, with the seconds since the last one
    virtual void lateUpdate(float) {}  // the same, but after the update of all others. For what follows something, such as a camera

    // Another component of the same entity. Don't keep the reference, because components move in memory.
    template <typename T> T& get() { return world->get<T>(self); }
    entt::registry& registry() { return *world; }
    entt::entity entity() const { return self; }
    const Input& input() const { return *keys; } // of this frame, only for the updates
    Particles& particles() { return *air; }      // the same

private:
    friend void updateBehaviors(entt::registry& registry, Particles& particles, const Input& input, float seconds);
    template <typename T, typename... Arguments>
    friend T& addBehavior(entt::registry& registry, entt::entity entity, Arguments&&... arguments);
    entt::registry* world = nullptr;
    Particles* air = nullptr;
    const Input* keys = nullptr;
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

// The arguments go to the constructor of T. An entity updates its behaviors in the order in which they were added.
template <typename T, typename... Arguments>
T& addBehavior(entt::registry& registry, entt::entity entity, Arguments&&... arguments) {
    auto made = std::make_unique<T>(std::forward<Arguments>(arguments)...);
    T& behavior = *made;
    Behavior& base = behavior;
    base.world = &registry;
    base.self = entity;
    registry.get_or_emplace<Behaviors>(entity).list.push_back(std::move(made));
    return behavior;
}

// The one of this class, so that one behavior can ask another. Null if the entity has none.
template <typename T>
T* findBehavior(entt::registry& registry, entt::entity entity) {
    if (const Behaviors* all = registry.try_get<Behaviors>(entity))
        for (const std::unique_ptr<Behavior>& behavior : all->list)
            if (T* found = dynamic_cast<T*>(behavior.get())) return found;
    return nullptr;
}

void updateBehaviors(entt::registry& registry, Particles& particles, const Input& input, float seconds); // the scene calls this every frame
