#pragma once

#include <entt/entt.hpp>
#include <glm/glm.hpp>
#include <type_traits>
#include <vector>

namespace vox
{
    // Which entity hangs on which. The two always have to agree, so only the functions below change them.
    struct Parent
    {
        entt::entity entity;
    };

    struct Children
    {
        std::vector<entt::entity> entities;
    };

    template <typename T>
    inline constexpr bool isHierarchy = std::is_same_v<T, Parent> || std::is_same_v<T, Children>;

    // For the engine itself. The game uses the functions of Entity with the same names.
    void SetParent(entt::registry& registry, entt::entity entity, entt::entity parent); // entt::null for none
    void SetActive(entt::registry& registry, entt::entity entity, bool active);

    // With its children. ActiveView skips them at once, but they are only deleted at the end of Scene::Update,
    // so this is safe while going over an ActiveView. registry.destroy is not, and it forgets the children.
    void Destroy(entt::registry& registry, entt::entity entity);
    void DeleteDestroyed(entt::registry& registry); // Scene does this

    glm::vec3 GetWorldPosition(const entt::registry& registry, entt::entity entity);
    void SetWorldPosition(entt::registry& registry, entt::entity entity, glm::vec3 position);

    // From the entity's own space to the world: its Transform, and those of all its parents.
    glm::mat4 GetWorldMatrix(const entt::registry& registry, entt::entity entity);
}
