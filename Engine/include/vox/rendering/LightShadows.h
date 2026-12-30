#pragma once

#include "vox/rendering/DrawData.h"
#include "vox/rendering/Shader.h"
#include "vox/rendering/StorageBuffer.h"

#include <cstdint>
#include <glm/glm.hpp>
#include <vector>

namespace vox
{
    // The shadow maps of lamps and fires. A spot needs one, a light in all directions needs six.
    // They are kept, and only drawn again when something around the light has changed. So lamps on a street cost almost nothing.
    // There is room for 16 lights with six maps and 8 with one. If more are on the screen, those closest to its middle get them.
    class LightShadows
    {
    public:
        LightShadows();
        ~LightShadows();
        LightShadows(const LightShadows &) = delete;
        LightShadows &operator=(const LightShadows &) = delete;

        // Gives the lights that want shadows their maps, and draws those that are not up to date.
        void Update(std::vector<LightData> &lights, const std::vector<DrawCall> &calls, const Shader &shader, const glm::mat4 &toScreen);
        void Bind(unsigned int textureSlot, unsigned int bufferSlot) const;

    private:
        // Something that was drawn into a map.
        struct Caster
        {
            std::uint64_t mesh;
            glm::mat4 transform;
            bool operator==(const Caster &) const = default;
        };

        // Room for the maps of one light, and what is in them.
        struct Place
        {
            int firstMap;
            int mapCount;
            glm::vec3 position{0};
            glm::vec3 direction{0};
            float range = 0; // 0 while it is empty
            float angle = 0;
            std::vector<Caster> casters;
            std::uint64_t lastUsed = 0; // the frame

            bool IsFor(const LightData &light) const;
        };

        Place *FindPlace(const LightData &light);
        void Fill(Place &place, const LightData &light, const std::vector<DrawCall> &calls, const Shader &shader);
        void CreateMaps();

        std::vector<Place> m_Places;
        std::vector<glm::mat4> m_Matrices; // for each map, from the world to the map
        StorageBuffer m_MatrixBuffer;
        std::uint64_t m_Frame = 0;
        unsigned int m_Framebuffer = 0;
        unsigned int m_Maps = 0; // one texture with many layers
    };
}
