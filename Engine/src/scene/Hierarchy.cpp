#include "vox/scene/Hierarchy.h"

#include "vox/scene/Active.h"
#include "vox/scene/Transform.h"

#include <cassert>

namespace vox
{
    // Is it this entity, or does it hang on it?
    [[maybe_unused]] static bool IsPartOf(const entt::registry& registry, entt::entity entity, entt::entity whole)
    {
        while (entity != whole)
        {
            const Parent* parent = registry.try_get<Parent>(entity);
            if (!parent) return false;
            entity = parent->entity;
        }
        return true;
    }

    static bool IsOff(const entt::registry& registry, entt::entity entity)
    {
        return registry.any_of<Disabled, DisabledByParent>(entity);
    }

    // Tells an entity and all below it if their parent is off.
    static void TellParentIsOff(entt::registry& registry, entt::entity entity, bool off)
    {
        if (off)
            registry.emplace_or_replace<DisabledByParent>(entity);
        else
            registry.remove<DisabledByParent>(entity);

        if (const Children* children = registry.try_get<Children>(entity))
            for (entt::entity child : children->entities)
                TellParentIsOff(registry, child, IsOff(registry, entity));
    }

    static void LeaveParent(entt::registry& registry, entt::entity entity)
    {
        const Parent* parent = registry.try_get<Parent>(entity);
        if (!parent) return;

        std::vector<entt::entity>& others = registry.get<Children>(parent->entity).entities;
        std::erase(others, entity);
        if (others.empty()) registry.remove<Children>(parent->entity);
        registry.remove<Parent>(entity);
    }

    void SetParent(entt::registry& registry, entt::entity entity, entt::entity parent)
    {
        assert(parent == entt::null || !IsPartOf(registry, parent, entity)); // it can't hang on itself
        assert(parent == entt::null || !registry.all_of<Destroyed>(parent));

        LeaveParent(registry, entity);
        if (parent != entt::null)
        {
            registry.emplace<Parent>(entity, parent);
            registry.get_or_emplace<Children>(parent).entities.push_back(entity);
        }
        TellParentIsOff(registry, entity, parent != entt::null && IsOff(registry, parent));
    }

    void SetActive(entt::registry& registry, entt::entity entity, bool active)
    {
        if (active)
            registry.remove<Disabled>(entity);
        else
            registry.emplace_or_replace<Disabled>(entity);

        if (const Children* children = registry.try_get<Children>(entity))
            for (entt::entity child : children->entities)
                TellParentIsOff(registry, child, IsOff(registry, entity));
    }

    void Destroy(entt::registry& registry, entt::entity entity)
    {
        registry.emplace_or_replace<Destroyed>(entity);
        if (const Children* children = registry.try_get<Children>(entity))
            for (entt::entity child : children->entities)
                Destroy(registry, child);
    }

    static void Delete(entt::registry& registry, entt::entity entity)
    {
        LeaveParent(registry, entity);
        while (const Children* children = registry.try_get<Children>(entity)) // gone when the last child has left
            Delete(registry, children->entities.back());
        registry.destroy(entity);
    }

    void DeleteDestroyed(entt::registry& registry)
    {
        const auto view = registry.view<Destroyed>();
        const std::vector<entt::entity> entities(view.begin(), view.end()); // a copy, because the view gets smaller
        for (entt::entity entity : entities)
            if (registry.valid(entity)) // it may be gone already, with its parent
                Delete(registry, entity);
    }

    glm::vec3 GetWorldPosition(const entt::registry& registry, entt::entity entity)
    {
        const glm::vec3 position = registry.get<Transform>(entity).localPosition;
        const Parent* parent = registry.try_get<Parent>(entity);
        return parent ? glm::vec3(GetWorldMatrix(registry, parent->entity) * glm::vec4(position, 1)) : position; // most have none, and need no matrix
    }

    void SetWorldPosition(entt::registry& registry, entt::entity entity, glm::vec3 position)
    {
        if (const Parent* parent = registry.try_get<Parent>(entity)) // from the world into the space of the parent
            position = glm::vec3(glm::inverse(GetWorldMatrix(registry, parent->entity)) * glm::vec4(position, 1));
        registry.get<Transform>(entity).localPosition = position;
    }

    glm::mat4 GetWorldMatrix(const entt::registry& registry, entt::entity entity)
    {
        glm::mat4 matrix = registry.get<Transform>(entity).GetMatrix();
        while (const Parent* parent = registry.try_get<Parent>(entity))
        {
            entity = parent->entity;
            matrix = registry.get<Transform>(entity).GetMatrix() * matrix;
        }
        return matrix;
    }
}
