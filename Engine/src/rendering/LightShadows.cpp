#include "vox/rendering/LightShadows.h"

#include <glad/gl.h>
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <utility>

namespace vox
{
    static constexpr int size = 512;       // pixels of one map
    static constexpr int placesForSix = 16;
    static constexpr int placesForOne = 8;
    static constexpr int mapCount = placesForSix * 6 + placesForOne; // with 2 bytes for each pixel, 52 MB

    LightShadows::LightShadows()
        : m_Matrices(mapCount, glm::mat4(1))
    {
        for (int i = 0; i < placesForSix; ++i)
            m_Places.push_back({i * 6, 6});
        for (int i = 0; i < placesForOne; ++i)
            m_Places.push_back({placesForSix * 6 + i, 1});
    }

    LightShadows::~LightShadows()
    {
        glDeleteFramebuffers(1, &m_Framebuffer);
        glDeleteTextures(1, &m_Maps);
    }

    void LightShadows::CreateMaps()
    {
        glCreateTextures(GL_TEXTURE_2D_ARRAY, 1, &m_Maps);
        glTextureStorage3D(m_Maps, 1, GL_DEPTH_COMPONENT16, size, size, mapCount);
        glTextureParameteri(m_Maps, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTextureParameteri(m_Maps, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTextureParameteri(m_Maps, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTextureParameteri(m_Maps, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

        glCreateFramebuffers(1, &m_Framebuffer);
        glNamedFramebufferDrawBuffer(m_Framebuffer, GL_NONE); // no colors
    }

    // One map can't look to all sides at once, and gets coarse long before that.
    static int CountMaps(const LightData& light)
    {
        return light.shadowAngle > glm::radians(150.0f) ? 6 : 1;
    }

    bool LightShadows::Place::IsFor(const LightData& light) const
    {
        if (CountMaps(light) != mapCount || light.position != position || light.range != range) return false;
        return mapCount == 6 || (light.direction == direction && light.shadowAngle == angle);
    }

    void LightShadows::Update(std::vector<LightData>& lights, const std::vector<DrawCall>& calls, const Shader& shader, const glm::mat4& toScreen)
    {
        ++m_Frame;

        // Those that want shadows, the ones closest to the middle of the screen first.
        std::vector<std::pair<float, LightData*>> wanting;
        for (LightData& light : lights)
        {
            if (light.shadowAngle <= 0) continue;
            const glm::vec4 place = toScreen * glm::vec4(light.position, 1);
            wanting.push_back({glm::length(glm::vec2(place)) / std::max(place.w, 0.001f), &light});
        }
        if (wanting.empty()) return;
        std::stable_sort(wanting.begin(), wanting.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
        int left[] = {placesForOne, placesForSix};
        std::erase_if(wanting, [&](const auto& entry) { return left[CountMaps(*entry.second) == 6]-- <= 0; });

        if (!m_Maps) CreateMaps(); // only now, because a game without these shadows doesn't need the memory

        // First those that still have their maps, so the others don't take them away.
        std::vector<std::pair<Place*, LightData*>> chosen;
        for (bool haveMaps : {true, false})
            for (auto& [distance, light] : wanting)
            {
                if (!light) continue; // it has its place
                Place* place = FindPlace(*light);
                if (place->IsFor(*light) != haveMaps) continue;
                place->lastUsed = m_Frame;
                chosen.push_back({place, light});
                light = nullptr;
            }

        for (auto [place, light] : chosen)
        {
            Fill(*place, *light, calls, shader);
            light->firstMap = place->firstMap;
            light->mapCount = place->mapCount;
            const float half = place->mapCount == 6 ? glm::radians(45.0f) : light->shadowAngle / 2;
            light->mapPixel = 2 * glm::tan(half) / size;
        }
        m_MatrixBuffer.SetData(m_Matrices.data(), m_Matrices.size() * sizeof(glm::mat4));
    }

    // The place with the maps of this light, or else the one that was not used for the longest time.
    LightShadows::Place* LightShadows::FindPlace(const LightData& light)
    {
        Place* oldest = nullptr;
        for (Place& place : m_Places)
        {
            if (place.mapCount != CountMaps(light) || place.lastUsed == m_Frame) continue;
            if (place.IsFor(light)) return &place;
            if (!oldest || place.lastUsed < oldest->lastUsed) oldest = &place;
        }
        return oldest; // never null: there are not more lights than places
    }

    void LightShadows::Fill(Place& place, const LightData& light, const std::vector<DrawCall>& calls, const Shader& shader)
    {
        // A bit wider than the light, so its edge doesn't fall on the edge of the map.
        const float angle = place.mapCount == 6 ? glm::radians(90.0f) : light.shadowAngle + 0.05f;
        const bool moved = !place.IsFor(light);
        if (moved)
        {
            // Further away with a longer range, because the distances have only 65536 steps, and most of them are close to the light.
            const glm::mat4 projection = glm::perspective(angle, 1.0f, std::max(0.05f, light.range / 100), light.range);

            // The same order as sideOf in mesh.frag.
            const glm::vec3 sides[] = {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}};
            for (int i = 0; i < place.mapCount; ++i)
            {
                const glm::vec3 way = place.mapCount == 6 ? sides[i] : light.direction;
                const glm::vec3 up = glm::abs(way.y) > 0.9f ? glm::vec3(0, 0, 1) : glm::vec3(0, 1, 0); // anything but the way itself
                m_Matrices[place.firstMap + i] = projection * glm::lookAt(light.position, light.position + way, up);
            }
        }

        // What can put a shadow into its light?
        std::vector<Caster> casters;
        std::vector<const DrawCall*> close;
        for (const DrawCall& call : calls)
        {
            if (!call.castsShadows || glm::distance(call.middle, light.position) > light.range + call.radius) continue;
            if (place.mapCount == 1 && !IsInView(m_Matrices[place.firstMap], call.middle, call.radius)) continue;
            casters.push_back({call.shadowMesh->GetNumber(), call.transform});
            close.push_back(&call);
        }

        if (moved || casters != place.casters)
        {
            glBindFramebuffer(GL_FRAMEBUFFER, m_Framebuffer);
            glViewport(0, 0, size, size);
            glEnable(GL_DEPTH_TEST);
            shader.Use();
            for (int map = place.firstMap; map < place.firstMap + place.mapCount; ++map)
            {
                glNamedFramebufferTextureLayer(m_Framebuffer, GL_DEPTH_ATTACHMENT, m_Maps, 0, map);
                glClear(GL_DEPTH_BUFFER_BIT);
                shader.Set("shadowMap", m_Matrices[map]);
                for (const DrawCall* call : close)
                {
                    if (!IsInView(m_Matrices[map], call->middle, call->radius)) continue;
                    shader.Set("model", call->transform);
                    call->shadowMesh->Bind();
                    glDrawArrays(GL_TRIANGLES, 0, call->shadowMesh->GetVertexCount());
                }
            }

            place.position = light.position;
            place.direction = light.direction;
            place.range = light.range;
            place.angle = light.shadowAngle;
            place.casters = std::move(casters);
        }
    }

    void LightShadows::Bind(unsigned int textureSlot, unsigned int bufferSlot) const
    {
        glBindTextureUnit(textureSlot, m_Maps);
        m_MatrixBuffer.Bind(bufferSlot);
    }
}
