#pragma once

#include "vox/core/ClientOnly.h"

#include <glm/glm.hpp>

namespace vox
{
    // The world as the sun sees it: for each pixel, how far the sunlight gets. What is behind that is in the shadow.
    class ShadowMap
    {
    public:
        ShadowMap();
        ~ShadowMap();
        ShadowMap(const ShadowMap &) = delete;
        ShadowMap &operator=(const ShadowMap &) = delete;

        // Moves it to where the camera looks. toScreen is the camera's projection * view.
        // It covers the part of the ground at height 0 that is on the screen, and what stands on it.
        void Follow(const glm::mat4 &toScreen, glm::vec3 toSun);

        void Bind() const;                        // empties it, and from here on everything is drawn into it
        void BindDepth(unsigned int slot) const;  // so a shader can read it

        const glm::mat4 &GetMatrix() const { return m_Matrix; }   // from the world to the map
        float GetPixelSize() const { return m_PixelSize; }        // in units of the world

    private:
        unsigned int m_Framebuffer = 0;
        unsigned int m_Depth = 0;
        glm::mat4 m_Matrix{1};
        float m_PixelSize = 0;
    };
}
