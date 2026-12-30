#pragma once

#include "vox/scene/Active.h"
#include "vox/scene/Entity.h"

#include <entt/entt.hpp>
#include <tuple>
#include <utility>

namespace vox
{
    // What Scene::Each gives to a loop: each entity together with references to its components.
    // It is an ActiveView, but with an Entity instead of the number that EnTT uses.
    template <typename... T>
    class EntityRange
    {
        using Inner = decltype(ActiveView<T...>(std::declval<entt::registry &>()).each());

    public:
        explicit EntityRange(entt::registry &registry) : m_Registry(&registry), m_Inner(ActiveView<T...>(registry).each()) {}

        // What "for (auto [...] : range)" needs: where it is, how to get to the next one, and what is there.
        class Iterator
        {
        public:
            using Place = decltype(std::declval<const Inner &>().begin());

            Iterator(entt::registry &registry, Place place) : m_Registry(&registry), m_Place(place) {}

            auto operator*() const
            {
                return std::apply([this](entt::entity id, auto &...components)
                    {
                        return std::tuple<Entity, decltype(components)...>(Entity(*m_Registry, id), components...);
                    },
                    *m_Place
                );
            }

            Iterator &operator++()
            {
                ++m_Place;
                return *this;
            }

            template <typename End>
            bool operator!=(const End &end) const { return m_Place != end; }

        private:
            entt::registry *m_Registry;
            Place m_Place;
        };

        Iterator begin() const { return {*m_Registry, m_Inner.begin()}; }
        auto end() const { return m_Inner.end(); }

    private:
        entt::registry *m_Registry;
        Inner m_Inner;
    };
}
