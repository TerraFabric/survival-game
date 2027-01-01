#include "vox/scene/Scene.h"

#include <utility>

#include "vox/debug/Profiler.h"
#include "vox/scene/Active.h"

namespace vox
{
    void Scene::Update(float seconds)
    {
        for (NamedSystem& system : m_Systems)
        {
            ProfileScope scope(system.name);
            system.run(*this, seconds);
        }
        // Now that no system goes over the entities.
        DeleteRemoved(m_Registry);
        DeleteDestroyed(m_Registry);
    }
}
