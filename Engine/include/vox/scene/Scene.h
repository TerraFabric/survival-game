#pragma once

#include <cassert>
#include <entt/entt.hpp>
#include <functional>
#include <string>
#include <utility>
#include <vector>

#include "vox/scene/Entity.h"
#include "vox/scene/EntityRange.h"

namespace vox
{
    // One part of the game, such as the menu or the world, with its own entities.
    // It knows nothing about the window or the picture, so a server can have one too. RenderScene draws it.
    class Scene
    {
    public:
        // Logic that goes over all entities with certain components. It gets its scene, and the seconds since the last time.
        using System = std::function<void(Scene&, float)>;

        Scene() = default;
        Scene(const Scene&) = delete;
        Scene& operator=(const Scene&) = delete;

        // They run in the order in which they were added. The name is for the Profiler: that of its function
        inline void AddSystem(const std::string& name, System system)
        {
            m_Systems.push_back({name, std::move(system)});
        }

        // the entity is valid until Destroy is called
        // every entity has a Transform
        inline Entity CreateEntity()
        {
            Entity entity = {m_Registry, m_Registry.create()};
            entity.Add<Transform>();
            return entity;
        }

        // All entities with these components, without what is switched off:
        //     for (auto [entity, transform, player] : scene.Each<Transform, Player>())
        // Write "auto", the components are references anyway. One without data, such as "struct Enemy {};", is not in the list.
        template <typename... T>
        EntityRange<T...> Each()
        {
            return EntityRange<T...>(m_Registry);
        }

        // Data of the whole scene, one of each type, such as the time of day. What each entity has of its own is a component.
        template <typename T, typename... Args>
        T& Add(Args&&... args)
        {
            assert(!Has<T>());
            return m_Registry.ctx().emplace<T>(std::forward<Args>(args)...);
        }

        template <typename T>
        T& Get()
        {
            assert(Has<T>());
            return m_Registry.ctx().get<T>();
        }

        template <typename T>
        bool Has() const
        {
            return m_Registry.ctx().contains<T>();
        }

        void Update(float seconds); // runs all systems once

    private:
        struct NamedSystem
        {
            std::string name;
            System run;
        };

        entt::registry m_Registry; // holds the entities and their components
        std::vector<NamedSystem> m_Systems;
    };
}
