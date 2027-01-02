#pragma once

#include "vox/rendering/DrawData.h"
#include "vox/rendering/Framebuffer.h"
#include "vox/rendering/GraphicsTimer.h"
#include "vox/rendering/LightShadows.h"
#include "vox/rendering/Mesh.h"
#include "vox/rendering/Shader.h"
#include "vox/rendering/ShadowMap.h"
#include "vox/rendering/StorageBuffer.h"
#include "vox/rendering/Texture.h"
#include "vox/scene/Components.h"
#include "vox/scene/Environment.h"
#include "vox/scene/Raycast.h"

#include <glm/glm.hpp>
#include <optional>
#include <vector>

namespace vox
{
    // How many window pixels each pixel of the picture covers. A whole number when the zoom is one, so all of them are equal squares.
    float GetPictureScale(const Camera& camera, glm::ivec2 windowSize);
    glm::ivec2 GetPictureSize(glm::ivec2 windowSize, float scale); // enough pixels to fill the window

    // Draws the world into a small picture, then enlarges it to fill the window. That is the pixelated look.
    // It needs OpenGL, so create it after the Window and destroy it before.
    class Renderer
    {
    public:
        Renderer();
        ~Renderer();
        Renderer(const Renderer&) = delete;
        Renderer& operator=(const Renderer&) = delete;

        void SetCamera(const Camera& camera, const glm::mat4& transform); // the transform says where it is and where it looks
        void SetSun(const Sun& sun) { m_Sun = sun; }
        void SetSky(glm::vec3 color) { m_Sky = color; }
        void SetFog(const Fog& fog, glm::vec3 from);                      // only for the next Draw. The distance counts from there
        void SetFieldOfView(const FieldOfView& view) { m_FieldOfView = &view; } // only for the next Draw, and it has to exist until then
        void AddToDraw(const MeshRenderer& renderer, const glm::mat4& transform); // its mesh has to exist until Draw
        void AddLight(const Light& light, const glm::mat4& transform);    // the transform says where it is and where it points
        void Draw(glm::ivec2 windowSize);                                 // draws all that was added, and forgets it

        // The line under this pixel of the window, in the picture of the last Draw.
        MouseRay GetMouseRay(glm::vec2 mouse, glm::ivec2 windowSize) const;

    private:
        void DrawShadows(const glm::mat4& toScreen);            // into the shadow map, as the sun sees the world
        void DrawWorld(const glm::mat4& toScreen);              // into the small picture
        void DrawMesh(const DrawCall& call);                    // one of them
        void DrawHidden(const glm::mat4& toScreen);             // the shapes with a hiddenColor, where something is in front of them
        void DrawSeeThrough(const glm::mat4& toScreen);         // those with a color that is see-through, after all others
        void SetFinishView(const glm::mat4& toScreen);          // the field of view, for DrawFinish
        void DrawFinish(const glm::mat4& toScreen);                                  // the small picture again, now with the edge lines
        void DrawToWindow(glm::ivec2 windowSize, float scale);  // the finished picture, enlarged

        Camera m_Camera;
        glm::mat4 m_CameraTransform{1};
        Sun m_Sun;
        glm::vec3 m_Sky{0};
        std::optional<Fog> m_Fog;
        glm::vec3 m_FogFrom{0};
        const FieldOfView* m_FieldOfView = nullptr;
        std::vector<DrawCall> m_DrawCalls;
        std::vector<LightData> m_Lights;

        Shader m_ShadowShader;
        Shader m_MeshShader;
        Shader m_HiddenShader;
        Shader m_FinishShader;
        Shader m_EnlargeShader;

        ShadowMap m_ShadowMap; // of the sun
        LightShadows m_LightShadows;
        StorageBuffer m_LightBuffer;
        StorageBuffer m_RayBuffer; // of the field of view
        Framebuffer m_Picture{Framebuffer::Kind::World};
        Framebuffer m_Finished{Framebuffer::Kind::Color}; // a shader can't read the picture it draws into, so we need two
        Texture m_White; // one pixel, for surfaces without a texture
        GraphicsTimer m_ShadowTimer{"Shadows"};
        GraphicsTimer m_WorldTimer{"World"};
        GraphicsTimer m_FinishTimer{"Edge lines and enlarging"};
        unsigned int m_EmptyVertexArray = 0; // for shapes that the shader makes by itself
    };
}
