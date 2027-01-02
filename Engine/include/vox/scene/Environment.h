#pragma once

#include "vox/core/ClientOnly.h"

#include "vox/scene/Entity.h"

#include <glm/glm.hpp>
#include <vector>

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

    // What someone sees from his place in the world, as seen from above. The picture is darker where he can't see.
    struct FieldOfView
    {
        // How far he sees to each side, in units, until something is in the way. They go around him in equal steps, from -180 to 180 degrees:
        // 0 is +z and 90 is +x, as when a Transform is turned around y. Empty: there is no field of view, and nothing is darker
        std::vector<float> rays;
        glm::vec2 eyes{0};      // x and z, where the rays start
        glm::vec2 front{0, 1};  // where he looks to, 1 long
        float startAhead = 0;   // in units. He sees nothing that is less than this in front of his eyes
        float angle = 0;        // in radians, all that he sees in front of him
        float softAngle = 0;    // it gets dark over so much at both sides of it
        float elsewhere = 0.5f; // how bright the rest is, 0 to 1
    };

    // How the whole scene looks. There is only one of each, so these are not components.
    // Every scene of a SceneManager has it: scene.Get<Environment>().
    struct Environment
    {
        Entity mainCamera; // draws the world. Without one, nothing is drawn
        Sun sun;
        Fog fog;
        FieldOfView fieldOfView;
        glm::vec3 sky{0.10f, 0.16f, 0.24f}; // where nothing is drawn
    };
}
