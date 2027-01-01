#pragma once

#include "vox/core/ClientOnly.h"

#include "vox/scene/Environment.h"

namespace vox
{
    // The cells of a Brightness on the graphics card, one pixel for each.
    class BrightnessTexture
    {
    public:
        BrightnessTexture() = default;
        ~BrightnessTexture();
        BrightnessTexture(const BrightnessTexture&) = delete;
        BrightnessTexture& operator=(const BrightnessTexture&) = delete;

        void Update(const Brightness& brightness);
        void Bind(unsigned int slot) const;

    private:
        unsigned int m_ID = 0;
        glm::ivec2 m_Size{0};
    };
}
