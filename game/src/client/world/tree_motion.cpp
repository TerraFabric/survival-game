#define GLM_ENABLE_EXPERIMENTAL // for euler_angles
#include "tree_motion.h"
#include "effects.h"
#include "shared/trees.h"
#include <engine/scene/components.h>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtx/euler_angles.hpp>

// What we remember about each tree.
struct TreeMotion {
    float angle;         // around y, when it stands still
    int hits;            // that we have seen
    float sinceHit = 10; // seconds
    float falling = 0;   // seconds
};

void moveTrees(entt::registry& registry, Particles& particles, float seconds) {
    for (auto [entity, tree, transform] : registry.view<const Tree, Transform>().each()) {
        TreeMotion* motion = registry.try_get<TreeMotion>(entity);
        if (!motion) motion = &registry.emplace<TreeMotion>(entity, transform.angles.y, tree.hits);
        motion->sinceHit += seconds;
        if (motion->hits != tree.hits) {
            motion->sinceHit = 0;
            treeIsHit(particles, transform.position, tree.direction, typeOf(tree.id).leafColor);
        }
        motion->hits = tree.hits;

        // How far it leans. A hit makes it swing a few times, less and less.
        float lean = 0.05f * glm::sin(motion->sinceHit * 30) * glm::exp(-motion->sinceHit * 6);
        if (tree.falling) {
            const float lands = fallSeconds * 0.9f; // then it lies still for a moment
            if (motion->falling < lands && motion->falling + seconds >= lands) treeLands(particles, transform.position, tree.direction, typeOf(tree.id).leafColor);
            motion->falling += seconds;
            float done = glm::min(motion->falling / lands, 1.0f);
            lean += glm::radians(86.0f) * done * done * done;                    // slow at first, then faster and faster
        }

        // Lean around the line on the ground that is square to the direction. Then find the three angles for it.
        glm::vec3 around(glm::cos(tree.direction), 0, -glm::sin(tree.direction));
        glm::mat4 turned = glm::rotate(glm::mat4(1), lean, around) * glm::rotate(glm::mat4(1), motion->angle, glm::vec3(0, 1, 0));
        glm::extractEulerAngleYXZ(turned, transform.angles.y, transform.angles.x, transform.angles.z);
    }
}
