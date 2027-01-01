#include "vox/rendering/Renderer.h"

#include "vox/debug/Profiler.h"

#include <glad/gl.h>
#include <algorithm>
#include <glm/gtc/constants.hpp>
#include <string>

namespace vox
{
    // The picture has at least this many pixels, unless the window is smaller.
    static constexpr glm::ivec2 smallestPicture{480, 270};
    static constexpr unsigned char white[] = {255, 255, 255, 255};

    static bool IsSeeThrough(const DrawCall& call)
    {
        return call.color.a < 1;
    }

    static bool ShowsWhenHidden(const DrawCall& call)
    {
        return call.hiddenColor.a > 0 && !IsSeeThrough(call);
    }

    Renderer::Renderer()
        : m_ShadowShader(SHADER_FOLDER "shadow.vert", SHADER_FOLDER "shadow.frag"),
          m_MeshShader(SHADER_FOLDER "mesh.vert", SHADER_FOLDER "mesh.frag"),
          m_HiddenShader(SHADER_FOLDER "mesh.vert", SHADER_FOLDER "hidden.frag"),
          m_FinishShader(SHADER_FOLDER "finish.vert", SHADER_FOLDER "finish.frag"),
          m_EnlargeShader(SHADER_FOLDER "finish.vert", SHADER_FOLDER "enlarge.frag"),
          m_White({1, 1}, white)
    {
        glCreateVertexArrays(1, &m_EmptyVertexArray); // OpenGL refuses to draw without one
    }

    Renderer::~Renderer()
    {
        glDeleteVertexArrays(1, &m_EmptyVertexArray);
    }

    void Renderer::SetCamera(const Camera& camera, const glm::mat4& transform)
    {
        m_Camera = camera;
        m_CameraTransform = transform;
    }

    void Renderer::SetFog(const Fog& fog, glm::vec3 from)
    {
        m_Fog = fog;
        m_FogFrom = from;
    }

    void Renderer::AddToDraw(const MeshRenderer& renderer, const glm::mat4& transform)
    {
        const Mesh& mesh = *renderer.mesh;
        const Mesh& shadow = renderer.shadowMesh ? *renderer.shadowMesh : mesh;
        const glm::vec3 middle(transform * glm::vec4(shadow.GetMiddle(), 1));
        m_DrawCalls.push_back({&mesh, &shadow, transform, middle, shadow.GetRadius(), renderer.edgeLines, renderer.castsShadows, renderer.keepsBrightness, renderer.highlight, renderer.color, renderer.hiddenColor});
    }

    void Renderer::AddLight(const Light& light, const glm::mat4& transform)
    {
        if (light.range <= 0)
            return;

        LightData data;
        data.position = glm::vec3(transform[3]);
        data.range = light.range;
        data.color = light.color;
        data.direction = -glm::normalize(glm::vec3(transform[2])); // its own -z, in the world

        // A cosine is never below -1, so with these every place is inside of the cone.
        data.coneEnd = -3;
        data.coneFull = -2;
        if (light.type == Light::Type::Spot)
        {
            const float half = light.angle / 2;
            data.coneEnd = glm::cos(half);
            data.coneFull = std::max(glm::cos(half * 0.9f), data.coneEnd + 0.0001f); // a short soft edge, never of 0
        }
        if (light.castsShadows)
            data.shadowAngle = light.type == Light::Type::Spot ? light.angle : glm::two_pi<float>();
        m_Lights.push_back(data);
    }

    float GetPictureScale(const Camera& camera, glm::ivec2 windowSize)
    {
        const int normal = std::max(1, std::min(windowSize.x / smallestPicture.x, windowSize.y / smallestPicture.y));
        if (camera.type == Camera::Type::Perspective)
            return static_cast<float>(normal);

        const int smallest = std::min(normal, 2); // with less than 2, it would no longer look pixelated
        return std::max(static_cast<float>(smallest), normal + camera.zoom);
    }

    glm::ivec2 GetPictureSize(glm::ivec2 windowSize, float scale)
    {
        // Rounded up to an even number, or the middle would be half a pixel off.
        return glm::ivec2(glm::ceil(glm::vec2(windowSize) / (2 * scale))) * 2;
    }

    void Renderer::Draw(glm::ivec2 windowSize)
    {
        if (windowSize.x > 0 && windowSize.y > 0) // it is 0 when the window is minimized
        {
            const float scale = GetPictureScale(m_Camera, windowSize);
            const glm::ivec2 pictureSize = GetPictureSize(windowSize, scale);
            m_Picture.Resize(pictureSize);
            m_Finished.Resize(pictureSize);

            // The transform goes from the camera to the world. We need the way back.
            const glm::mat4 view = glm::inverse(m_CameraTransform);
            const glm::mat4 toScreen = m_Camera.GetProjection(m_Picture.GetSize()) * view;

            // What a light doesn't show on the screen, we don't need.
            std::erase_if(m_Lights, [&](const LightData& light) { return !IsInView(toScreen, light.position, light.range); });

            m_ShadowTimer.Begin();
            DrawShadows(toScreen);
            m_ShadowTimer.End();
            m_WorldTimer.Begin();
            DrawWorld(toScreen);
            m_WorldTimer.End();
            m_FinishTimer.Begin();
            DrawFinish(toScreen);
            DrawToWindow(windowSize, scale);
            m_FinishTimer.End();
        }

        m_DrawCalls.clear();
        m_Lights.clear();
        m_Fog.reset();
        m_FieldOfView = nullptr;
    }

    MouseRay Renderer::GetMouseRay(glm::vec2 mouse, glm::ivec2 windowSize) const
    {
        const glm::vec2 pictureSize(m_Picture.GetSize());
        if (pictureSize.x <= 0 || pictureSize.y <= 0) return {}; // nothing was drawn yet

        // From the middle of the window, first in pixels of the picture, then from -1 to 1. On the screen y goes up.
                glm::vec2 place = (mouse - glm::vec2(windowSize / 2)) / GetPictureScale(m_Camera, windowSize);
        place = place / (pictureSize / 2.0f) * glm::vec2(1, -1);

        // The way back from the screen to the world, for the closest and the furthest place that the camera sees there.
        const glm::mat4 toWorld = m_CameraTransform * glm::inverse(m_Camera.GetProjection(m_Picture.GetSize()));
        const glm::vec4 close = toWorld * glm::vec4(place, -1, 1);
        const glm::vec4 far = toWorld * glm::vec4(place, 1, 1);
        const glm::vec3 origin = glm::vec3(close) / close.w;
        return {origin, glm::normalize(glm::vec3(far) / far.w - origin)};
    }

    void Renderer::DrawShadows(const glm::mat4& toScreen)
    {
        ProfileScope scope("Shadows");
        m_ShadowMap.Follow(toScreen, glm::normalize(m_Sun.direction));
        m_ShadowMap.Bind();
        glEnable(GL_DEPTH_TEST); // only draw a pixel if it is closer than what is already there

        m_ShadowShader.Use();
        m_ShadowShader.Set("shadowMap", m_ShadowMap.GetMatrix());
        for (const DrawCall& call : m_DrawCalls)
        {
            if (!call.castsShadows)
                continue;
            m_ShadowShader.Set("model", call.transform);
            call.shadowMesh->Bind();
            glDrawArrays(GL_TRIANGLES, 0, call.shadowMesh->GetVertexCount()); // textures don't matter here
        }

        m_LightShadows.Update(m_Lights, m_DrawCalls, m_ShadowShader, toScreen);
    }

    void Renderer::DrawWorld(const glm::mat4& toScreen)
    {
        ProfileScope scope("World");
        m_Picture.Bind();
        glEnable(GL_DEPTH_TEST);
        glClearColor(m_Sky.r, m_Sky.g, m_Sky.b, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
        const float nothing[] = {0, 0, 0, 0};
        glClearBufferfv(GL_COLOR, 1, nothing); // the normals: where nothing is drawn, there are no edge lines

        m_MeshShader.Use();
        m_MeshShader.Set("camera", toScreen);
        m_MeshShader.Set("toShadowMap", m_ShadowMap.GetMatrix());
        m_MeshShader.Set("shadowPixel", m_ShadowMap.GetPixelSize());
        m_MeshShader.Set("toSun", glm::normalize(m_Sun.direction));
        m_MeshShader.Set("sunLight", m_Sun.light);
        m_MeshShader.Set("sunShade", m_Sun.shade);
        m_ShadowMap.BindDepth(1); // "binding = 1" in mesh.frag

        m_LightBuffer.SetData(m_Lights.data(), m_Lights.size() * sizeof(LightData));
        m_LightBuffer.Bind(0); // "binding = 0" of the buffer in mesh.frag, textures count separately
        m_MeshShader.Set("lightCount", static_cast<int>(m_Lights.size()));
        m_LightShadows.Bind(2, 1); // the texture with "binding = 2" and the buffer with "binding = 1"

        for (const DrawCall& call : m_DrawCalls)
            if (!IsSeeThrough(call) && !ShowsWhenHidden(call)) DrawMesh(call);

        // All that can be in front of them is there now. They come after their hidden parts, so these never cover what we see of them.
        DrawHidden(toScreen);
        m_MeshShader.Use();
        for (const DrawCall& call : m_DrawCalls)
            if (ShowsWhenHidden(call)) DrawMesh(call);
        DrawSeeThrough(toScreen);
    }

    void Renderer::DrawHidden(const glm::mat4& toScreen)
    {
        glDepthFunc(GL_GREATER); // the other way around: only where something closer is there already
        glDepthMask(GL_FALSE);   // but that stays the closest
        glColorMaski(1, GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE); // and it keeps its normals, for its edge lines
        glEnablei(GL_BLEND, 0);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

        // The stencil is a small number for each pixel. It counts what we draw there, and only the first one counts.
        // Or the color would be stronger where two sides of a shape, or two shapes, are behind each other.
        glEnable(GL_STENCIL_TEST);
        glStencilFunc(GL_EQUAL, 0, 0xFF);
        glStencilOp(GL_KEEP, GL_KEEP, GL_INCR);

        m_HiddenShader.Use();
        m_HiddenShader.Set("camera", toScreen);
        for (const DrawCall& call : m_DrawCalls)
        {
            if (!ShowsWhenHidden(call)) continue;
            m_HiddenShader.Set("model", call.transform);
            m_HiddenShader.Set("hiddenColor", call.hiddenColor);
            call.mesh->Bind();
            glDrawArrays(GL_TRIANGLES, 0, call.mesh->GetVertexCount()); // textures don't matter here
        }

        glDisable(GL_STENCIL_TEST);
        glDisablei(GL_BLEND, 0);
        glColorMaski(1, GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
        glDepthMask(GL_TRUE);
        glDepthFunc(GL_LESS);
    }

    void Renderer::DrawMesh(const DrawCall& call)
    {
        m_MeshShader.Set("model", call.transform);
        m_MeshShader.Set("edgeLines", call.edgeLines);
        m_MeshShader.Set("keepsBrightness", call.keepsBrightness);
        m_MeshShader.Set("highlight", call.highlight);
        m_MeshShader.Set("tint", call.color);
        call.mesh->Bind();
        for (const Surface& surface : call.mesh->GetSurfaces())
        {
            (surface.texture ? *surface.texture : m_White).Bind(0); // "binding = 0" in mesh.frag
            glDrawArrays(GL_TRIANGLES, surface.firstVertex, surface.vertexCount);
        }
    }

    // Their color is mixed with what is there already, so they come last, and the furthest one first.
    void Renderer::DrawSeeThrough(const glm::mat4& toScreen)
    {
        std::vector<const DrawCall*> calls;
        for (const DrawCall& call : m_DrawCalls)
            if (IsSeeThrough(call)) calls.push_back(&call);
        const auto getDepth = [&](const DrawCall* call) { return (toScreen * glm::vec4(call->middle, 1)).z; };
        std::sort(calls.begin(), calls.end(), [&](const DrawCall* a, const DrawCall* b) { return getDepth(a) > getDepth(b); });

        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        for (const DrawCall* call : calls)
        {
            // Twice: first only how far away each pixel is, and then the color where it is that far.
            // So nobody sees its own back side through it, which would look like a box of glass.
            glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
            DrawMesh(*call);
            glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
            glDepthFunc(GL_LEQUAL);
            glEnablei(GL_BLEND, 0); // only the color, not the normals
            DrawMesh(*call);
            glDisablei(GL_BLEND, 0);
            glDepthFunc(GL_LESS);
        }
    }

    void Renderer::SetFinishView(const glm::mat4& toScreen)
    {
        const bool hasView = m_FieldOfView && !m_FieldOfView->rays.empty();
        m_FinishShader.Set("hasView", hasView);
        if (!hasView) return;
        const FieldOfView& view = *m_FieldOfView;
        m_RayBuffer.SetData(view.rays.data(), view.rays.size() * sizeof(float));
        m_RayBuffer.Bind(0);
        m_FinishShader.Set("toWorld", glm::inverse(toScreen));
        m_FinishShader.Set("eyes", view.eyes);
        m_FinishShader.Set("front", view.front);
        m_FinishShader.Set("startAhead", view.startAhead);
        m_FinishShader.Set("cosineDark", glm::cos(view.angle / 2));
        m_FinishShader.Set("cosineBright", glm::cos(view.angle / 2 - view.softAngle));
        m_FinishShader.Set("elsewhere", view.elsewhere);
    }

    void Renderer::DrawFinish(const glm::mat4& toScreen)
    {
        m_Finished.Bind();
        glDisable(GL_DEPTH_TEST);

        m_Picture.BindColor(0); // the bindings in finish.frag
        m_Picture.BindNormals(1);
        m_Picture.BindDepth(2);

        const bool perspective = m_Camera.type == Camera::Type::Perspective;
        const float height = static_cast<float>(m_Picture.GetSize().y);
        m_FinishShader.Use();
        m_FinishShader.Set("nearPlane", m_Camera.nearPlane);
        m_FinishShader.Set("farPlane", m_Camera.farPlane);
        m_FinishShader.Set("perspective", perspective);
        // With perspective this is at a distance of 1, and it grows with the distance.
        m_FinishShader.Set("pixelSize", perspective ? 2 * glm::tan(m_Camera.fov / 2) / height : 1 / m_Camera.pixelsPerUnit);

        // Mostly up, some to the right of the screen, and a bit towards the camera.
        const glm::vec3 right(m_CameraTransform[0]);
        const glm::vec3 up(0, 1, 0);
        m_FinishShader.Set("lineSide", 0.5f * right + up + 0.25f * glm::cross(right, up));

        const Fog fog = m_Fog.value_or(Fog{.strength = 0});
        const glm::vec3 cameraWay = -glm::normalize(glm::vec3(m_CameraTransform[2]));
        const float origin = glm::dot(m_FogFrom - glm::vec3(m_CameraTransform[3]), cameraWay); // how far it is from the camera
        m_FinishShader.Set("fogColor", fog.color);
        m_FinishShader.Set("fogStart", origin + fog.start);
        m_FinishShader.Set("fogEnd", origin + std::max(fog.end, fog.start + 0.001f));
        m_FinishShader.Set("fogStrength", fog.strength);

        SetFinishView(toScreen);

        glBindVertexArray(m_EmptyVertexArray);
        glDrawArrays(GL_TRIANGLES, 0, 3); // one triangle that covers the whole picture, see finish.vert
    }

    void Renderer::DrawToWindow(glm::ivec2 windowSize, float scale)
    {
        Framebuffer::BindWindow(windowSize);
        glDisable(GL_DEPTH_TEST);

        m_Finished.BindColor(0); // "binding = 0" in enlarge.frag
        m_EnlargeShader.Use();
        m_EnlargeShader.Set("windowMiddle", glm::vec2(windowSize / 2));
        m_EnlargeShader.Set("scale", scale);

        glBindVertexArray(m_EmptyVertexArray);
        glDrawArrays(GL_TRIANGLES, 0, 3); // one triangle that covers the whole window, see finish.vert
    }
}
