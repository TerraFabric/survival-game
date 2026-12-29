#pragma once
#include "engine/animation/animated_model.h"
#include "engine/renderer/camera.h"
#include "engine/renderer/fog.h"
#include "engine/renderer/mesh.h"
#include "engine/renderer/sight.h"
#include "engine/renderer/sun.h"
#include "engine/renderer/texture.h"
#include "engine/renderer/ui.h"
#include "engine/renderer/wind.h"
#include <functional>
#include <glm/glm.hpp>
#include <memory>
#include <vector>

class Particles;
class Shader; // private to the engine

// Draws the world into a small picture, then enlarges it to fill the window.
// The draw functions only make a list. present() draws it, because the shadows
// can't be worked out before every shape is known.
class Renderer {
public:
    // Without zoom, the picture shows at least this many pixels.
    static constexpr int width = 480;
    static constexpr int height = 270;

    Renderer();
    ~Renderer();
    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    // Set these before drawing.
    void setCamera(const Camera& camera, glm::vec3 target);
    void setSun(const Sun& sun);
    void setFog(const Fog& fog);    // without it, there is none
    void setWind(const Wind& wind); // the same
    void setSight(const Sight& sight, glm::vec3 position); // the same

    // A 3D shape. The angles turn it around x, y and z, in radians. "inside" moves it before that, for what is part of something else.
    // Above the height visibleTo, only its shadow is there.
    void drawMesh(const Mesh& mesh, glm::vec3 position, glm::vec3 angles,
                  bool edgeLines = true, bool castsShadow = true, bool hidesCharacters = true,
                  bool facesCamera = false, const glm::mat4& inside = glm::mat4(1), float visibleTo = 1000);

    // The same for glass: we see what is behind it.
    void drawGlass(const Mesh& mesh, glm::vec3 position, glm::vec3 angles, float visibleTo = 1000);

    // A shape with a skeleton. The matrices say how each bone moves, see AnimatedModel::matrices.
    // Without a list of parts, it draws all of them. With a silhouette, what is behind other things shows as a flat color.
    void drawAnimated(const AnimatedModel& model, const std::vector<glm::mat4>& matrices, glm::vec3 position, glm::vec3 angles,
                      const std::vector<ShownPart>& parts = {}, bool silhouette = false);

    // A bright line around a shape, also where something is in front of it. Strength 1 is the brightest.
    void drawOutline(const Mesh& mesh, glm::vec3 position, glm::vec3 angles, float strength);

    // A shape that isn't really there, such as something about to be placed: see-through, and mostly in one color.
    void drawPreview(const Mesh& mesh, glm::vec3 position, glm::vec3 angles, glm::vec4 color);

    // An upright image, standing with the middle of its bottom edge at position.
    void drawSprite(const Texture& texture, glm::vec3 position);

    void drawParticles(const Particles& particles);

    // Lights up what is around this place, such as a fire does. It makes no shadows, and shines through things.
    // Only the ones closest to the camera's target count, see mostLights.
    void drawLight(glm::vec3 position, glm::vec3 color, float radius);

    // A flat square of ground. The corner is the one with the lowest x and z.
    void drawGround(const Texture& texture, glm::vec3 corner, float size);

    Ui ui; // boxes and text over the game

    bool shadows = true, edgeLines = true; // what the player chose, see graphics.h

    // Application calls this after the scene's render.
    void present(int windowWidth, int windowHeight);

private:
    struct Shape {
        const Mesh* mesh;
        glm::mat4 model;
        bool edgeLines;
        bool castsShadow;
        bool hidesCharacters;
        bool facesCamera = false;
        float visibleTo = 1000;
        bool onlyShadow = false; // it is not on the screen, but its shadow can be
    };

    struct Outline {
        Shape shape;
        float strength;
    };

    struct Preview {
        Shape shape;
        glm::vec4 color;
    };

    struct AnimatedShape {
        unsigned int vertexArray;
        std::vector<ShownPart> parts;
        glm::mat4 model;
        std::vector<glm::mat4> matrices;
        bool silhouette;
    };

    // A rectangle in the world: its top left corner and its two sides. Must match quad.vert.
    struct Quad {
        glm::vec3 corner; float unused = 0; // the graphics card wants groups of 4 floats
        glm::vec3 right;  float repeatX = 1;
        glm::vec3 down;   float repeatY = 1;
    };
    struct QuadGroup { // quads that share a texture are drawn together
        unsigned int texture;
        std::vector<Quad> quads;
    };

    struct Light {
        glm::vec3 position, color;
        float radius;
    };

    struct Dot { // one particle. Must match particle.vert
        glm::vec4 position, color, size;
    };

    // Can something of this size be on the screen? Far: units that it may be outside of it.
    bool isOnScreen(glm::vec3 position, float radius, float far = 0) const;
    float shadowReach(float height) const; // how far away the shadow of something this high can fall
    glm::mat4 placeInWorld(glm::vec3 position, glm::vec3 angles) const;
    void addQuad(const Texture& texture, const Quad& quad);
    void drawShape(const Shader& shader, const Shape& shape, const Shape* before = nullptr); // before: the one that this shader drew last
    void drawShapes(const Shader& shader, const std::function<bool(const Shape&)>& isWanted);
    void sendLights();
    void drawSurfaces(const std::vector<Surface>& surfaces); // of the vertex array that is bound
    void drawAnimatedShapes(const Shader& shader, bool onlySilhouettes);
    void drawPanes();
    void drawSilhouettes();
    void drawQuads();
    void drawOutlines();
    void drawPreviews();
    void drawDots();
    void resizePicture(glm::ivec2 size);

    Camera camera;
    // Far from the middle of the world, a float is no longer exact enough for whole pixels. So everything that is drawn
    // is moved to around this place first, which stays close to the camera. All positions below are seen from here.
    glm::vec3 origin{0};
    glm::vec3 screenRight{0}, screenDown{0}; // how far one unit in x, y and z goes on the screen, in units
    glm::vec3 target{0}; // what the camera follows, always in the middle of the screen
    Sun sun;
    Fog fog;
    Wind wind;
    Sight sight;
    glm::vec3 sightFrom{0};
    std::vector<Shape> shapes;
    std::vector<Shape> panes; // of glass
    std::vector<Outline> outlines;
    std::vector<Preview> previews;
    std::vector<AnimatedShape> animatedShapes;
    std::vector<QuadGroup> quadGroups;
    std::vector<Dot> dots;
    std::vector<Light> lights;

    std::unique_ptr<Shader> shadowShader;
    std::unique_ptr<Shader> meshShader;
    std::unique_ptr<Shader> skinnedShadowShader; // the same two, for shapes with a skeleton
    std::unique_ptr<Shader> skinnedShader;
    std::unique_ptr<Shader> silhouetteShader;
    std::unique_ptr<Shader> markShader; // shapes that get an outline
    std::unique_ptr<Shader> previewShader;
    std::unique_ptr<Shader> quadShader; // sprites and ground
    std::unique_ptr<Shader> particleShader;
    std::unique_ptr<Shader> finishShader; // edge lines and fog
    std::unique_ptr<Shader> enlargeShader; // from the small picture to the window

    // The world is drawn into these three textures, then the edge lines and the fog make the finished one.
    glm::ivec2 pictureSize{0}; // changes with the window and the zoom
    unsigned int picture = 0; // colors
    unsigned int normals = 0; // which way each pixel's surface faces
    unsigned int depth = 0;   // how far away each pixel is
    unsigned int framebuffer = 0;
    unsigned int marks = 0;   // which pixels get an outline around them
    unsigned int marksFramebuffer = 0;
    unsigned int finished = 0;
    unsigned int finishedFramebuffer = 0;

    unsigned int shadowMap = 0;   // how far the sunlight gets, a texture
    unsigned int shadowFramebuffer = 0;
    unsigned int quadBuffer = 0;
    unsigned int particleBuffer = 0;
    unsigned int boneBuffer = 0;
    unsigned int emptyVertexArray = 0;
    unsigned int white = 0; // a texture of one pixel, for surfaces that have none
};
