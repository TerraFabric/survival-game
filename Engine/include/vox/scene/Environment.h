#pragma once

#include "vox/core/ClientOnly.h"

#include "vox/scene/Entity.h"

#include <glm/glm.hpp>

namespace vox
{
    // The light that comes from far away, and the only one that shines everywhere. At night it can be the moon.
    struct Sun
    {
        glm::vec3 direction{0.6f, 1.0f, 0.35f}; // from the ground towards the sun
        glm::vec3 light{1.10f, 1.07f, 1.00f};   // color where it shines
        glm::vec3 shade{0.50f, 0.55f, 0.68f};   // color where it doesn't, a little blue
    };

    // Things fade into a color with distance, in the direction the camera looks.
    struct Fog
    {
        bool enabled = false;
        glm::vec3 color{0.24f, 0.40f, 0.60f};
        float start = 1.5f;     // in units, no fog before this
        float end = 8;          // full fog from here on
        float strength = 0.85f; // how much full fog hides: 0 nothing, 1 everything

        // The distance counts from this entity: with the player, what is around him stays clear.
        // Without one, or after it is destroyed, it counts from the camera.
        Entity from;
    };

    // How the whole scene looks. There is only one of each, so these are not components.
    // Every scene of a SceneManager has it: scene.Get<Environment>().
    struct Environment
    {
        Entity mainCamera; // draws the world. Without one, nothing is drawn
        Sun sun;
        Fog fog;
        glm::vec3 sky{0.10f, 0.16f, 0.24f}; // where nothing is drawn
    };
}
