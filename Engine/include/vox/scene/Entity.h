#pragma once

#include "vox/scene/Active.h"
#include "vox/scene/Hierarchy.h"
#include "vox/scene/Remove.h"
#include "vox/scene/Transform.h"

#include <cassert>
#include <entt/entt.hpp>
#include <type_traits>
#include <utility>
#include <vector>

namespace vox
{
    // Easier access to one entity. It only knows where the entity is, so copies are the same entity.
    // Don't use it after its scene is gone. To go over many entities, use Scene::Each.
    class Entity
    {
    public:
        Entity() = default; // no entity
        Entity(entt::registry& registry, entt::entity id) : m_Registry(&registry), m_ID(id) {}

        // The arguments are the values of the component, in their order. Don't keep the reference, because components move in memory.
        template <typename T, typename... Args>
        decltype(auto) Add(Args&&... args)
        {
            return vox::Add<T>(*m_Registry, m_ID, std::forward<Args>(args)...);
        }

        template <typename T>
        T& Get() const
        {
            return m_Registry->get<T>(m_ID);
        }

        template <typename T>
        bool Has() const
        {
            return m_Registry->all_of<T>(m_ID) && !m_Registry->all_of<Removed<T>>(m_ID);
        }

        // Safe while going over Scene::Each.
        template <typename T>
        void Remove()
        {
            vox::Remove<T>(*m_Registry, m_ID);
        }

        inline glm::vec3 GetWorldPosition() const { return glm::vec3(GetWorldMatrix()[3]); } // the last column of the matrix
        void SetWorldPosition(glm::vec3 position) { vox::SetWorldPosition(*m_Registry, m_ID, position); }

        // From here on its Transform is relative to the parent, and it is switched off and destroyed together with it.
        // The values of the Transform stay the same. Entity() as the parent makes it stand alone again.
        void SetParent(Entity parent)
        {
            assert(!parent.m_Registry || parent.m_Registry == m_Registry); // both in the same scene
            vox::SetParent(*m_Registry, m_ID, parent.m_ID);
        }
        Entity GetParent() const // not valid if it has none
        {
            const Parent* parent = m_Registry->try_get<Parent>(m_ID);
            return parent ? Entity(*m_Registry, parent->entity) : Entity();
        }
        std::vector<Entity> GetChildren() const // only its own, not the children of those
        {
            std::vector<Entity> result;
            if (const Children* children = m_Registry->try_get<Children>(m_ID))
                for (entt::entity id : children->entities)
                    if (const Entity child(*m_Registry, id); child.IsValid()) result.push_back(child);
            return result;
        }
        glm::mat4 GetWorldMatrix() const { return vox::GetWorldMatrix(*m_Registry, m_ID); }

        // Switches the whole entity on or off, with its children. Each child and component remembers if it was on itself.
        void SetActive(bool active) { vox::SetActive(*m_Registry, m_ID, active); }
        bool IsActive() const { return !m_Registry->any_of<Disabled, DisabledByParent>(m_ID); }
        bool IsActiveSelf() const { return !m_Registry->all_of<Disabled>(m_ID); } // without looking at its parents

        // Switches one component on or off.
        template <typename T>
        void SetEnabled(bool enabled)
        {
            static_assert(!std::is_same_v<T, Transform>, "A Transform can't be switched off. Use SetActive for the whole entity.");
            static_assert(!isHierarchy<T>, "Use SetParent.");
            assert(Has<T>());
            if (enabled)
                m_Registry->remove<Off<T>>(m_ID);
            else
                m_Registry->emplace_or_replace<Off<T>>(m_ID);
        }

        // Is it there, and are both the component and the entity switched on?
        template <typename T>
        bool IsEnabled() const
        {
            return Has<T>() && !m_Registry->any_of<Disabled, DisabledByParent, Off<T>>(m_ID);
        }

        void Destroy() { vox::Destroy(*m_Registry, m_ID); } // with its children. Safe while going over Scene::Each
        bool IsValid() const // false after Destroy
        {
            return m_Registry && m_Registry->valid(m_ID) && !m_Registry->all_of<Destroyed>(m_ID);
        }

        operator entt::entity() const { return m_ID; }

    private:
        entt::registry* m_Registry = nullptr;
        entt::entity m_ID = entt::null;
    };
}
