#pragma once

#include <entt/entt.hpp>

namespace vox
{
    // Tags that switch things off without losing their values. Set them with Entity::SetActive and Entity::SetEnabled.
    struct Disabled {};         // the whole entity
    struct DisabledByParent {}; // a parent of it is off. Its own Disabled stays as it was
    struct Destroyed {};        // Destroy was called, it is deleted at the end of Scene::Update

    template <typename T>
    struct Off {}; // only its component T

    template <typename T>
    struct Removed {}; // Remove was called, T is deleted at the end of Scene::Update. Always together with Off<T>

    // All entities with these components, without what is switched off. The game uses Scene::Each.
    template <typename... T>
    auto ActiveView(entt::registry &registry)
    {
        return registry.view<T...>(entt::exclude<Disabled, DisabledByParent, Destroyed, Off<T>...>);
    }
}
