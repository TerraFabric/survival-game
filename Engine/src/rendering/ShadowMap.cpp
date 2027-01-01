#include "vox/rendering/ShadowMap.h"

#include <glad/gl.h>
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <optional>

namespace vox
{
    static constexpr int size = 2048;            // pixels
    static constexpr float farthest = 60;        // units from the middle. A camera with perspective can see endlessly far
    static constexpr float heightOfThings = 4;   // units more on each side, for what stands on the ground at the edge
    static constexpr float depthRange = 100;     // units towards the sun and away from it

    ShadowMap::ShadowMap()
    {
        glCreateTextures(GL_TEXTURE_2D, 1, &m_Depth);
        glTextureStorage2D(m_Depth, 1, GL_DEPTH_COMPONENT32F, size, size);
        glTextureParameteri(m_Depth, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTextureParameteri(m_Depth, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

        // Outside of the map, the light gets as far as possible: no shadows there.
        const float lit[] = {1, 1, 1, 1};
        glTextureParameteri(m_Depth, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
        glTextureParameteri(m_Depth, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
        glTextureParameterfv(m_Depth, GL_TEXTURE_BORDER_COLOR, lit);

        glCreateFramebuffers(1, &m_Framebuffer);
        glNamedFramebufferTexture(m_Framebuffer, GL_DEPTH_ATTACHMENT, m_Depth, 0);
        glNamedFramebufferDrawBuffer(m_Framebuffer, GL_NONE); // no colors
    }

    ShadowMap::~ShadowMap()
    {
        glDeleteFramebuffers(1, &m_Framebuffer);
        glDeleteTextures(1, &m_Depth);
    }

    // The place on the ground that is drawn at this place of the screen, from -1 to 1. Nothing if we see the sky there.
    static std::optional<glm::vec3> FindGround(const glm::mat4& toWorld, glm::vec2 screen)
    {
        const glm::vec4 a = toWorld * glm::vec4(screen, -1, 1);
        const glm::vec4 b = toWorld * glm::vec4(screen, 1, 1);
        const glm::vec3 nearby = glm::vec3(a) / a.w;
        const glm::vec3 distant = glm::vec3(b) / b.w;
        if (nearby.y <= distant.y) return std::nullopt; // looks up
        const float way = nearby.y / (nearby.y - distant.y); // 0 is nearby, 1 is distant
        if (way < 0 || way > 1) return std::nullopt;
        return glm::mix(nearby, distant, way);
    }

    void ShadowMap::Follow(const glm::mat4& toScreen, glm::vec3 toSun)
    {
        const glm::mat4 toWorld = glm::inverse(toScreen);
        const glm::vec3 middle = FindGround(toWorld, {0, 0}).value_or(glm::vec3(0));

        // As large as it has to be, but not larger, or the shadows get coarse.
        float radius = 0;
        for (glm::vec2 corner : {glm::vec2(-1, -1), glm::vec2(1, -1), glm::vec2(-1, 1), glm::vec2(1, 1)})
        {
            const std::optional<glm::vec3> ground = FindGround(toWorld, corner);
            radius = std::max(radius, ground ? glm::distance(*ground, middle) : farthest);
        }
        radius = std::min(glm::ceil(radius + heightOfThings), farthest); // whole units, so it rarely changes
        m_PixelSize = 2 * radius / size;

        // A camera without perspective that looks along the sunlight. It moves in whole pixels of the map,
        // or the edges of the shadows would flicker while the camera moves.
        const glm::mat4 view = glm::lookAt(toSun, glm::vec3(0), glm::vec3(0, 0, -1));
        glm::vec3 center = glm::vec3(view * glm::vec4(middle, 1));
        center.x = glm::round(center.x / m_PixelSize) * m_PixelSize;
        center.y = glm::round(center.y / m_PixelSize) * m_PixelSize;
        m_Matrix = glm::ortho(center.x - radius, center.x + radius, center.y - radius, center.y + radius,
                       -center.z - depthRange, -center.z + depthRange) *
                   view;
    }

    void ShadowMap::Bind() const
    {
        glBindFramebuffer(GL_FRAMEBUFFER, m_Framebuffer);
        glViewport(0, 0, size, size);
        glClear(GL_DEPTH_BUFFER_BIT);
    }

    void ShadowMap::BindDepth(unsigned int slot) const
    {
        glBindTextureUnit(slot, m_Depth);
    }
}
