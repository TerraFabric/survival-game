#pragma once
#include <engine/scene/behavior.h>
#include <random>

class Mesh;
struct Wind;

// Turns the wheel of a windmill, and draws the wind that blows past it. Both models are loaded from assets/props. See Looks.
class Windmill : public Behavior {
public:
    explicit Windmill(const Mesh& wheel) : wheelMesh(wheel) {}

private:
    // Only its front moves. It leaves a trail of particles behind that stay where they are and fade.
    struct WindLine {
        glm::vec3 position;
        float wave;       // how far the wave is when it starts, so they are not all the same
        float length;     // units
        float walked = 0; // units so far
        float ahead = 0;  // units it still has to go in this frame
    };

    void start() override;
    void update(float seconds) override;
    void addLines(const Wind& wind, float seconds);
    void move(WindLine& line, const Wind& wind, float seconds);

    const Mesh& wheelMesh;
    entt::entity wheel = entt::null; // only here to be seen, the rules don't know it
    std::vector<WindLine> lines;
    std::minstd_rand random;
};
