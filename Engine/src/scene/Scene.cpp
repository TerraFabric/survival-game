#include "vox/scene/Scene.h"

#include <utility>

#include "vox/scene/Active.h"

namespace vox
{
    void Scene::Update(float seconds)
    {
        for (System& system : m_Systems)
        {
            system(*this, seconds);
        }
        // Now that no system goes over the entities.
        DeleteRemoved(m_Registry);
        DeleteDestroyed(m_Registry);
    }
}
