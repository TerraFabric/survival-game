#include "engine/renderer/renderer.h"
#include "shader.h"
#include "engine/animation/animated_model.h"
#include "engine/renderer/particles.h"
#include <glad/glad.h>
#include <algorithm>
#include <format>
#include <glm/gtc/matrix_transform.hpp>

static const int shadowMapSize = 2048; // pixels
static const int mostLights = 16; // must match the shaders that have lampLight()
static const float shadowArea = 48;    // units of the world it covers without zoom, a bit more than the screen shows

// A texture we draw into, the size of the small picture.
static GLuint makeTarget(GLenum format, glm::ivec2 size) {
    GLuint texture = 0;
    glCreateTextures(GL_TEXTURE_2D, 1, &texture);
    glTextureStorage2D(texture, 1, format, size.x, size.y);
    return texture;
}

Renderer::Renderer()
    : shadowShader(std::make_unique<Shader>("mesh.vert", "shadow.frag")),
      meshShader(std::make_unique<Shader>("mesh.vert", "mesh.frag")),
      skinnedShadowShader(std::make_unique<Shader>("skinned.vert", "shadow.frag")),
      skinnedShader(std::make_unique<Shader>("skinned.vert", "mesh.frag")),
      silhouetteShader(std::make_unique<Shader>("skinned.vert", "silhouette.frag")),
      markShader(std::make_unique<Shader>("mesh.vert", "mark.frag")),
      previewShader(std::make_unique<Shader>("mesh.vert", "preview.frag")),
      quadShader(std::make_unique<Shader>("quad.vert", "quad.frag")),
      particleShader(std::make_unique<Shader>("particle.vert", "particle.frag")),
      finishShader(std::make_unique<Shader>("finish.vert", "finish.frag")),
      enlargeShader(std::make_unique<Shader>("finish.vert", "enlarge.frag")) {
    fog.strength = 0;
    wind.strength = 0;
    sight.strength = 0;
    // present() makes the textures for these, because it knows the size.
    glCreateFramebuffers(1, &framebuffer);
    glCreateFramebuffers(1, &marksFramebuffer);
    glCreateFramebuffers(1, &finishedFramebuffer);
    const GLenum outputs[] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1};
    glNamedFramebufferDrawBuffers(framebuffer, 2, outputs);

    // The shadow map only has depth, no colors. Outside of it, everything is lit.
    glCreateTextures(GL_TEXTURE_2D, 1, &shadowMap);
    glTextureStorage2D(shadowMap, 1, GL_DEPTH_COMPONENT24, shadowMapSize, shadowMapSize);
    glTextureParameteri(shadowMap, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTextureParameteri(shadowMap, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTextureParameteri(shadowMap, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTextureParameteri(shadowMap, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
    const float farthest[] = {1, 1, 1, 1};
    glTextureParameterfv(shadowMap, GL_TEXTURE_BORDER_COLOR, farthest);
    glCreateFramebuffers(1, &shadowFramebuffer);
    glNamedFramebufferTexture(shadowFramebuffer, GL_DEPTH_ATTACHMENT, shadowMap, 0);
    glNamedFramebufferDrawBuffer(shadowFramebuffer, GL_NONE);

    white = makeTarget(GL_RGBA8, {1, 1});
    const unsigned char full[] = {255, 255, 255, 255};
    glClearTexImage(white, 0, GL_RGBA, GL_UNSIGNED_BYTE, full);

    glCreateBuffers(1, &quadBuffer);
    glCreateBuffers(1, &particleBuffer);
    glCreateBuffers(1, &boneBuffer);
    glCreateVertexArrays(1, &emptyVertexArray); // OpenGL refuses to draw without one, even if it is empty
    glEnable(GL_DEPTH_TEST); // only draw a pixel if it is closer than what is already there
}

Renderer::~Renderer() {
    glDeleteFramebuffers(1, &framebuffer);
    glDeleteTextures(1, &picture);
    glDeleteTextures(1, &normals);
    glDeleteTextures(1, &depth);
    glDeleteFramebuffers(1, &marksFramebuffer);
    glDeleteTextures(1, &marks);
    glDeleteFramebuffers(1, &finishedFramebuffer);
    glDeleteTextures(1, &finished);
    glDeleteFramebuffers(1, &shadowFramebuffer);
    glDeleteTextures(1, &shadowMap);
    glDeleteTextures(1, &white);
    glDeleteBuffers(1, &quadBuffer);
    glDeleteBuffers(1, &particleBuffer);
    glDeleteBuffers(1, &boneBuffer);
    glDeleteVertexArrays(1, &emptyVertexArray);
}

// The size of a texture can't change, so make new ones.
void Renderer::resizePicture(glm::ivec2 size) {
    if (size == pictureSize) return;
    pictureSize = size;
    for (unsigned int* texture : {&picture, &normals, &depth, &marks, &finished})
        glDeleteTextures(1, texture);

    picture = makeTarget(GL_RGBA8, size);
    normals = makeTarget(GL_RGBA8, size);
    depth = makeTarget(GL_DEPTH24_STENCIL8, size); // the stencil is a small number for each pixel, see drawSilhouettes
    marks = makeTarget(GL_R8, size); // one number for each pixel is enough
    finished = makeTarget(GL_RGBA8, size);
    glTextureParameteri(finished, GL_TEXTURE_MIN_FILTER, GL_LINEAR); // blends between pixels, see enlarge.frag
    glTextureParameteri(finished, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTextureParameteri(finished, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTextureParameteri(finished, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glNamedFramebufferTexture(framebuffer, GL_COLOR_ATTACHMENT0, picture, 0);
    glNamedFramebufferTexture(framebuffer, GL_COLOR_ATTACHMENT1, normals, 0);
    glNamedFramebufferTexture(framebuffer, GL_DEPTH_STENCIL_ATTACHMENT, depth, 0);
    glNamedFramebufferTexture(marksFramebuffer, GL_COLOR_ATTACHMENT0, marks, 0);
    glNamedFramebufferTexture(finishedFramebuffer, GL_COLOR_ATTACHMENT0, finished, 0);
}

void Renderer::setCamera(const Camera& newCamera, glm::vec3 newTarget) {
    camera = newCamera;
    const float step = 64; // units
    if (glm::length(glm::vec2(newTarget.x - origin.x, newTarget.z - origin.z)) > step) origin = step * glm::round(glm::vec3(newTarget.x, 0, newTarget.z) / step);
    target = newTarget - origin;
    screenRight = camera.right();
    screenDown = camera.down() * glm::sin(camera.pitch) - glm::vec3(0, glm::cos(camera.pitch), 0); // higher things are further up
}

void Renderer::setSun(const Sun& newSun) { sun = newSun; }

void Renderer::setFog(const Fog& newFog) { fog = newFog; }

void Renderer::setWind(const Wind& newWind) { wind = newWind; }

void Renderer::setSight(const Sight& newSight, glm::vec3 position) {
    sight = newSight;
    sightFrom = position - origin;
}

bool Renderer::isOnScreen(glm::vec3 position, float radius, float far) const {
    if (pictureSize.x == 0) return true; // not known before the first picture
    const glm::vec3 offset = position - origin - target;
    const float moves = 2; // units, for the wind and the zoom since the last picture
    const float more = radius + far + moves, half = 0.5f / camera.pixelsPerUnit;
    return std::abs(glm::dot(offset, screenRight)) < float(pictureSize.x) * half + more && std::abs(glm::dot(offset, screenDown)) < float(pictureSize.y) * half + more;
}

float Renderer::shadowReach(float height) const {
    const glm::vec3 way = glm::normalize(sun.direction);
    return std::min(std::max(height, 0.0f) * glm::length(glm::vec2(way.x, way.z)) / std::max(way.y, 0.01f), shadowArea);
}

// From a shape's own space to the world: turn it, then move it to a whole pixel.
glm::mat4 Renderer::placeInWorld(glm::vec3 position, glm::vec3 angles) const {
    glm::mat4 model = glm::translate(glm::mat4(1), camera.snap(position - origin));
    model = glm::rotate(model, angles.y, glm::vec3(0, 1, 0));
    model = glm::rotate(model, angles.x, glm::vec3(1, 0, 0));
    return glm::rotate(model, angles.z, glm::vec3(0, 0, 1));
}

void Renderer::drawMesh(const Mesh& mesh, glm::vec3 position, glm::vec3 angles, bool edgeLines, bool castsShadow,
                        bool hidesCharacters, bool facesCamera, const glm::mat4& inside, float visibleTo) {
    const float radius = mesh.radius + glm::length(glm::vec3(inside[3]));
    const bool seen = isOnScreen(position, radius);
    if (!seen && !(castsShadow && shadows && isOnScreen(position, radius, shadowReach(position.y + radius)))) return; // most of what is loaded
    // What always faces the camera already has its corners on whole pixels.
    const glm::mat4 model = facesCamera ? glm::translate(glm::mat4(1), position - origin) : placeInWorld(position, angles);
    shapes.push_back({&mesh, model * inside, edgeLines, castsShadow, hidesCharacters, facesCamera, visibleTo, !seen});
}

void Renderer::drawGlass(const Mesh& mesh, glm::vec3 position, glm::vec3 angles, float visibleTo) {
    if (isOnScreen(position, mesh.radius)) panes.push_back({&mesh, placeInWorld(position, angles), false, false, false, false, visibleTo});
}

void Renderer::drawAnimated(const AnimatedModel& model, const std::vector<glm::mat4>& matrices, glm::vec3 position, glm::vec3 angles,
                            const std::vector<ShownPart>& parts, bool silhouette) {
    const float radius = 3; // of a person, with what he holds
    if (!isOnScreen(position, radius, shadows ? shadowReach(position.y + radius) : 0)) return;
    animatedShapes.push_back({model.vertexArray, parts, placeInWorld(position, angles), matrices, silhouette});
    if (parts.empty())
        for (const ModelPart& part : model.parts) animatedShapes.back().parts.push_back({&part});
}

void Renderer::drawOutline(const Mesh& mesh, glm::vec3 position, glm::vec3 angles, float strength) {
    outlines.push_back({{&mesh, placeInWorld(position, angles), false, false, false}, strength});
}

void Renderer::drawPreview(const Mesh& mesh, glm::vec3 position, glm::vec3 angles, glm::vec4 color) {
    previews.push_back({{&mesh, placeInWorld(position, angles), false, false, false}, color});
}

void Renderer::drawSprite(const Texture& texture, glm::vec3 position) {
    // The tilted camera makes upright things look shorter, so make the sprite taller to
    // cancel that out. Then each pixel of the image covers exactly one pixel of the picture.
    float w = texture.width / camera.pixelsPerUnit;
    float h = texture.height / camera.pixelsPerUnit / glm::cos(camera.pitch);
    float left = (texture.width / 2) / camera.pixelsPerUnit; // whole pixels, also for odd widths

    Quad quad;
    quad.corner = camera.snap(position - origin) + camera.right() * -left + glm::vec3(0, h, 0);
    quad.right = camera.right() * w;
    quad.down = {0, -h, 0};
    addQuad(texture, quad);
}

void Renderer::drawParticles(const Particles& particles) {
    for (const Particles::Particle& particle : particles.list)
        dots.push_back({glm::vec4(particle.position - origin, 1), glm::vec4(glm::vec3(particle.color), particle.color.a * particle.solid),
                        glm::vec4(particle.size, particle.glows ? 1 : 0, 0)});
}

void Renderer::drawLight(glm::vec3 position, glm::vec3 color, float radius) { lights.push_back({position - origin, color, radius}); }

void Renderer::drawGround(const Texture& texture, glm::vec3 corner, float size) {
    Quad quad;
    quad.corner = corner - origin;
    quad.right = {size, 0, 0};
    quad.down = {0, 0, size};
    addQuad(texture, quad);
}

void Renderer::addQuad(const Texture& texture, const Quad& quad) {
    if (quadGroups.empty() || quadGroups.back().texture != texture.id)
        quadGroups.push_back({texture.id, {}});
    quadGroups.back().quads.push_back(quad);
}

// The world as the sun sees it: a camera without perspective, looking along the sunlight.
static glm::mat4 sunMatrix(const Sun& sun, glm::vec3 target, float area) {
    glm::mat4 view = glm::lookAt(sun.direction, glm::vec3(0), glm::vec3(0, 0, -1));

    // Follow the camera, but move in whole shadow map pixels,
    // or the edges of the shadows flicker while walking.
    glm::vec3 center = glm::vec3(view * glm::vec4(target, 1));
    float pixel = area / shadowMapSize;
    center.x = glm::round(center.x / pixel) * pixel;
    center.y = glm::round(center.y / pixel) * pixel;

    float half = area / 2;
    return glm::ortho(center.x - half, center.x + half, center.y - half, center.y + half,
                      -center.z - 50, -center.z + 50) * view;
}

void Renderer::present(int windowWidth, int windowHeight) {
    float scale = camera.scale({windowWidth, windowHeight}); // window pixels for each pixel of the picture

    // Enough pixels to fill the window at the whole number below, so the textures stay the same
    // on the way from one step to the next. Rounded up to an even number, or the middle of the picture
    // would be half a pixel off, and the grass would no longer land exactly on pixels.
    int step = int(scale);
    glm::ivec2 half = (glm::ivec2(windowWidth, windowHeight) + 2 * step - 1) / (2 * step);
    resizePicture(glm::max(half, 1) * 2);

    glm::mat4 toScreen = camera.matrix(target, pictureSize);

    // When the picture shows more of the world, the shadows have to cover more too.
    float wider = std::max({1.0f, float(pictureSize.x) / width, float(pictureSize.y) / height});
    glm::mat4 fromSun = sunMatrix(sun, target, shadowArea * wider);

    for (const Shader* shader : {shadowShader.get(), meshShader.get(), markShader.get(), previewShader.get()}) { // all, so shadows and outlines sway too
        shader->set("windStrength", wind.strength);
        shader->set("windTime", wind.time);
        shader->set("origin", glm::vec2(origin.x, origin.z));
        shader->set("pixel", 1 / camera.pixelsPerUnit);
        shader->set("pixelDown", 1 / camera.pixelsPerUnit / glm::sin(camera.pitch));
        shader->set("cameraRight", glm::vec2(camera.right().x, camera.right().z));
        shader->set("cameraDown", glm::vec2(camera.down().x, camera.down().z));
    }

    // 1. Look from the sun, and store how far its light gets.
    glBindFramebuffer(GL_FRAMEBUFFER, shadowFramebuffer);
    glViewport(0, 0, shadowMapSize, shadowMapSize);
    glClear(GL_DEPTH_BUFFER_BIT);
    shadowShader->set("camera", fromSun);
    skinnedShadowShader->set("camera", fromSun);
    if (shadows) drawShapes(*shadowShader, [](const Shape& shape) { return shape.castsShadow; });
    if (shadows) drawAnimatedShapes(*skinnedShadowShader, false); // without them, the empty map says that everything is lit

    // 2. Look from the camera, and draw the small picture.
    glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
    glViewport(0, 0, pictureSize.x, pictureSize.y);
    glClearColor(0.10f, 0.16f, 0.24f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
    const float none[] = {0, 0, 0, 0};
    glClearNamedFramebufferfv(framebuffer, GL_COLOR, 1, none); // the normals
    for (const Shader* shader : {meshShader.get(), skinnedShader.get(), silhouetteShader.get(), previewShader.get(), quadShader.get(), particleShader.get()}) {
        shader->set("camera", toScreen);
        shader->set("sunMatrix", fromSun);
        shader->set("toSun", glm::normalize(sun.direction));
        shader->set("sunLight", sun.light);
        shader->set("sunShade", sun.shade);
    }
    sendLights();
    glBindTextureUnit(1, shadowMap);
    // The order matters: silhouettes appear behind what is already drawn, so grass comes after them.
    drawShapes(*meshShader, [](const Shape& shape) { return shape.hidesCharacters && !shape.onlyShadow; });
    drawSilhouettes();
    drawShapes(*meshShader, [](const Shape& shape) { return !shape.hidesCharacters && !shape.onlyShadow; });
    drawAnimatedShapes(*skinnedShader, false);
    drawQuads();
    drawPanes();
    drawPreviews(); // these last, because we can see the rest through them
    drawDots();
    shapes.clear();
    animatedShapes.clear();
    quadGroups.clear();

    glDisable(GL_DEPTH_TEST); // from here on, nothing is in front of something else
    markShader->set("camera", toScreen);
    drawOutlines();

    // 3. Add the edge lines, the fog and the outlines, going over every pixel once.
    glBindFramebuffer(GL_FRAMEBUFFER, finishedFramebuffer);
    glBindTextureUnit(0, picture);
    glBindTextureUnit(1, normals);
    glBindTextureUnit(2, depth);
    glBindTextureUnit(3, marks);
    finishShader->set("fogColor", fog.color);
    finishShader->set("targetDepth", (toScreen * glm::vec4(target, 1)).z * 0.5f + 0.5f); // -1 to 1 becomes 0 to 1
    // Zoomed out or looking flatter, we see further. The fog moves away then, or it would hide what we want to see.
    const float further = std::max(1.0f, float(pictureSize.y) / height) * std::max(1.0f, glm::cos(camera.pitch) / glm::sin(camera.pitch));
    finishShader->set("fogStart", fog.start * further);
    finishShader->set("fogEnd", fog.end * further);
    finishShader->set("lineSide", 0.5f * camera.right() + glm::vec3(0, 1, 0) + 0.25f * camera.down());
    finishShader->set("fogStrength", fog.strength);
    finishShader->set("toWorld", glm::inverse(toScreen));
    finishShader->set("sightFrom", glm::vec2(sightFrom.x, sightFrom.z));
    finishShader->set("sightWay", glm::vec2(glm::sin(sight.angle), glm::cos(sight.angle)));
    finishShader->set("sightWidth", sight.width);
    finishShader->set("sightNear", sight.near);
    finishShader->set("sightColor", sight.color);
    finishShader->set("sightStrength", sight.strength);
    fog.strength = 0; // the next scene may not have these
    wind.strength = 0;
    sight.strength = 0;
    finishShader->use();
    glBindVertexArray(emptyVertexArray);
    glDrawArrays(GL_TRIANGLES, 0, 3);

    // 4. Enlarge it to fill the window, from the middle. What doesn't fit is cut off.
    glBindFramebuffer(GL_FRAMEBUFFER, 0); // 0 is the window
    glViewport(0, 0, windowWidth, windowHeight);
    glBindTextureUnit(0, finished);
    enlargeShader->set("windowMiddle", glm::vec2(windowWidth / 2, windowHeight / 2)); // a whole pixel, also for odd sizes
    enlargeShader->set("scale", scale);
    enlargeShader->use();
    glDrawArrays(GL_TRIANGLES, 0, 3);

    // 5. The UI goes on top, straight into the window.
    ui.present({windowWidth, windowHeight});
    glEnable(GL_DEPTH_TEST);
}

// The closest ones, because every pixel has to look at each of them.
void Renderer::sendLights() {
    std::sort(lights.begin(), lights.end(), [&](const Light& a, const Light& b) { return glm::distance(a.position, target) < glm::distance(b.position, target); });
    if (lights.size() > mostLights) lights.resize(mostLights);
    for (const Shader* shader : {meshShader.get(), skinnedShader.get(), quadShader.get(), particleShader.get()}) {
        shader->set("lightCount", float(lights.size()));
        for (size_t i = 0; i < lights.size(); ++i) {
            shader->set(std::format("lights[{}]", i).c_str(), glm::vec4(lights[i].position, lights[i].radius));
            shader->set(std::format("lightColors[{}]", i).c_str(), lights[i].color);
        }
    }
    lights.clear();
}

void Renderer::drawShape(const Shader& shader, const Shape& shape, const Shape* before) {
    if (!before) shader.use();
    shader.set("model", shape.model);
    // A city has thousands of shapes, so only tell the graphics card what is different.
    if (!before || before->edgeLines != shape.edgeLines) shader.set("edgeLines", edgeLines && shape.edgeLines ? 1.0f : 0.0f);
    if (!before || before->facesCamera != shape.facesCamera) shader.set("facesCamera", shape.facesCamera ? 1.0f : 0.0f);
    if (!before || before->visibleTo != shape.visibleTo) shader.set("visibleTo", shape.visibleTo); // only mesh.frag has it
    if (!before || before->mesh != shape.mesh) glBindVertexArray(shape.mesh->vertexArray);
    drawSurfaces(shape.mesh->surfaces);
}

void Renderer::drawShapes(const Shader& shader, const std::function<bool(const Shape&)>& isWanted) {
    const Shape* before = nullptr;
    for (const Shape& shape : shapes) {
        if (!isWanted(shape)) continue;
        drawShape(shader, shape, before);
        before = &shape;
    }
}

void Renderer::drawSurfaces(const std::vector<Surface>& surfaces) {
    for (const Surface& surface : surfaces) {
        glBindTextureUnit(0, surface.texture ? surface.texture->id : white);
        glDrawArrays(GL_TRIANGLES, surface.firstVertex, surface.vertexCount);
    }
}

void Renderer::drawSilhouettes() {
    glDepthFunc(GL_GREATER); // the other way around: only draw a pixel if something is in front of it
    glDepthMask(false);      // but leave the stored distance as it is
    glColorMaski(1, false, false, false, false); // and the normals
    glEnable(GL_BLEND);      // see-through
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_STENCIL_TEST); // draw each pixel once, or an arm in front of the body would be a darker patch:
    glStencilFunc(GL_EQUAL, 0, 0xFF);       // only where the stencil is still 0,
    glStencilOp(GL_KEEP, GL_KEEP, GL_INCR); // and make it 1 after drawing

    drawAnimatedShapes(*silhouetteShader, true);

    glDisable(GL_STENCIL_TEST); // back to normal
    glDisable(GL_BLEND);
    glColorMaski(1, true, true, true, true);
    glDepthMask(true);
    glDepthFunc(GL_LESS);
}

// They don't hide anything, so their order doesn't matter much. No edge lines either: those of what is behind them stay.
void Renderer::drawPanes() {
    if (panes.empty()) return;
    glColorMaski(1, false, false, false, false);
    glDepthMask(false);
    glEnable(GL_CULL_FACE); // only the side that we look at, or it would count twice
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    meshShader->set("solid", 0.35f);
    const Shape* before = nullptr;
    for (const Shape& pane : panes) {
        drawShape(*meshShader, pane, before);
        before = &pane;
    }
    meshShader->set("solid", 1.0f);
    panes.clear();
    glDisable(GL_BLEND);
    glDisable(GL_CULL_FACE);
    glDepthMask(true);
    glColorMaski(1, true, true, true, true);
}

void Renderer::drawPreviews() {
    glColorMaski(1, false, false, false, false); // leave the normals as they are
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    for (const Preview& preview : previews) {
        previewShader->set("tint", preview.color);
        // Twice: first only how far away it is, and then the color, but only of what is closest.
        // Or we would see the back of the shape through its front.
        glColorMaski(0, false, false, false, false);
        glDepthFunc(GL_LEQUAL); // also when it is in exactly the same place as something real
        drawShape(*previewShader, preview.shape);
        glColorMaski(0, true, true, true, true);
        glDepthFunc(GL_EQUAL);
        drawShape(*previewShader, preview.shape);
        glDepthFunc(GL_LESS);
    }
    previews.clear();
    glDisable(GL_BLEND);
    glColorMaski(1, true, true, true, true);
}

// All with one call. They hide behind things, but don't hide anything themselves, so their order doesn't matter much.
void Renderer::drawDots() {
    if (dots.empty()) return;
    glColorMaski(1, false, false, false, false); // leave the normals and the distances as they are
    glDepthMask(false);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    particleShader->set("pictureSize", glm::vec2(pictureSize));
    particleShader->use();
    glNamedBufferData(particleBuffer, dots.size() * sizeof(Dot), dots.data(), GL_STREAM_DRAW);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, particleBuffer);
    glBindVertexArray(emptyVertexArray);
    glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, GLsizei(dots.size()));
    dots.clear();
    glDisable(GL_BLEND);
    glDepthMask(true);
    glColorMaski(1, true, true, true, true);
}

// Only marks where the shapes are. finish.frag makes the line, from the pixels next to a marked one.
void Renderer::drawOutlines() {
    glBindFramebuffer(GL_FRAMEBUFFER, marksFramebuffer);
    const float none[] = {0, 0, 0, 0};
    glClearNamedFramebufferfv(marksFramebuffer, GL_COLOR, 0, none);
    for (const Outline& outline : outlines) {
        markShader->set("strength", outline.strength);
        drawShape(*markShader, outline.shape);
    }
    outlines.clear();
}

void Renderer::drawAnimatedShapes(const Shader& shader, bool onlySilhouettes) {
    shader.use();
    shader.set("edgeLines", edgeLines ? 1.0f : 0.0f);
    shader.set("visibleTo", 1000.0f);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 1, boneBuffer);
    for (const AnimatedShape& shape : animatedShapes) {
        if (onlySilhouettes && !shape.silhouette) continue;
        glNamedBufferData(boneBuffer, shape.matrices.size() * sizeof(glm::mat4), shape.matrices.data(), GL_STREAM_DRAW);
        shader.set("model", shape.model);
        glBindVertexArray(shape.vertexArray);
        for (const ShownPart& shown : shape.parts) {
            shader.set("tint", shown.tint); // only mesh.frag has these
            shader.set("dirt", shown.dirt);
            shader.set("blood", shown.blood);
            drawSurfaces(shown.part->surfaces);
        }
    }
}

void Renderer::drawQuads() {
    quadShader->use();
    glBindVertexArray(emptyVertexArray);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, quadBuffer);
    for (const QuadGroup& group : quadGroups) {
        glNamedBufferData(quadBuffer, group.quads.size() * sizeof(Quad), group.quads.data(), GL_STREAM_DRAW);
        glBindTextureUnit(0, group.texture);
        glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, GLsizei(group.quads.size()));
    }
}
