#pragma once

#include "vox/rendering/Mesh.h"

#include <glm/glm.hpp>

namespace vox
{
    // A mesh that has to be drawn in this frame.
    struct DrawCall
    {
        const Mesh* mesh;
        const Mesh* shadowMesh; // often the same one
        glm::mat4 transform;
        glm::vec3 middle; // a ball around its shadowMesh, in the world
        float radius;
        bool edgeLines;
        bool castsShadows;
        bool keepsBrightness;
        float highlight;
        glm::vec4 color; // see MeshRenderer
        glm::vec4 hiddenColor;
    };

    // A light in this frame, the same as in mesh.frag. The shader reads the memory as it is, so the order and the sizes matter.
    // OpenGL starts each vec3 at a multiple of 16 bytes, so there is a number after each one.
    struct LightData
    {
        glm::vec3 position;
        float range;
        glm::vec3 color;
        float coneEnd;  // cosine of the angle from the middle of the cone to where it is dark
        glm::vec3 direction;
        float coneFull; // and to where it is still at its full strength
        int firstMap = -1;     // LightShadows sets these three. -1 without shadows
        int mapCount = 0;
        float mapPixel = 0;
        float shadowAngle = 0; // how wide it has to look for shadows, in radians. 0 if it doesn't want them
    };
    static_assert(sizeof(LightData) == 64);

    // Can a camera see some of this ball? toScreen is its projection * view. Sometimes true for one just outside of a corner.
    bool IsInView(const glm::mat4& toScreen, glm::vec3 middle, float radius);
}
