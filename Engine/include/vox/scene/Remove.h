#pragma once

#include "vox/scene/Active.h"
#include "vox/scene/Hierarchy.h"
#include "vox/scene/Transform.h"

#include <algorithm>
#include <entt/entt.hpp>
#include <type_traits>
#include <utility>
#include <vector>

namespace vox
{
    // Which types had components removed: for each, the function that deletes them. It is kept in the registry.
    struct Removals
    {
        std::vector<void (*)(entt::registry &)> deleters;
    };

    template <typename T>
    void DeleteRemovedOf(entt::registry &registry)
    {
        const auto view = registry.view<Removed<T>>();
        const std::vector<entt::entity> entities(view.begin(), view.end()); // a copy, because the view gets smaller
        for (entt::entity entity : entities)
            registry.remove<T, Off<T>, Removed<T>>(entity);
    }

    // For the engine itself. The game uses the functions of Entity with the same names.
    // Not registry.remove: that moves other components T in memory, and a loop over them would lose its place.
    // ActiveView skips the component at once, but it is only deleted at the end of Scene::Update.
    template <typename T>
    void Remove(entt::registry &registry, entt::entity entity)
    {
        static_assert(!std::is_same_v<T, Transform>, "A Transform can't be removed. Use Destroy for the whole entity.");
        static_assert(!isHierarchy<T>, "Use SetParent.");
        if (!registry.all_of<T>(entity)) return;

        registry.emplace_or_replace<Off<T>>(entity);
        registry.emplace_or_replace<Removed<T>>(entity);

        auto &deleters = registry.ctx().emplace<Removals>().deleters; // the one that is there, if there is one
        if (std::find(deleters.begin(), deleters.end(), &DeleteRemovedOf<T>) == deleters.end())
            deleters.push_back(&DeleteRemovedOf<T>);
    }

    // Not registry.emplace: that doesn't know that an old T may still wait to be deleted.
    template <typename T, typename... Args>
    decltype(auto) Add(entt::registry &registry, entt::entity entity, Args &&...args)
    {
        static_assert(!isHierarchy<T>, "Use SetParent.");
        if (registry.all_of<Removed<T>>(entity)) // keep the old one after all, with the new values
        {
            registry.remove<Off<T>, Removed<T>>(entity);
            return registry.replace<T>(entity, std::forward<Args>(args)...);
        }
        return registry.emplace<T>(entity, std::forward<Args>(args)...);
    }

    inline void DeleteRemoved(entt::registry &registry) // Scene does this
    {
        if (Removals *removals = registry.ctx().find<Removals>())
            for (auto deleteAll : std::exchange(removals->deleters, {}))
                deleteAll(registry);
    }
}
