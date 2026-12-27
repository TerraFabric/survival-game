#version 450 core
// Runs 4 times per particle, once for each corner.
struct Particle { vec4 position; vec4 color; vec4 size; }; // the size is in pixels. Its x and y are the size, and z is 1 if it glows
layout(std430, binding = 0) readonly buffer Particles { Particle particles[]; };
uniform mat4 camera;
uniform vec2 pictureSize;
out vec3 worldPosition;
out vec4 particleColor;
out float glow;

void main() {
    Particle particle = particles[gl_InstanceID];
    vec2 side = vec2(gl_VertexID % 2, gl_VertexID / 2); // (0,0) (1,0) (0,1) (1,1)
    worldPosition = particle.position.xyz;
    particleColor = particle.color;
    glow = particle.size.z;

    // Start at a whole pixel, so each one is sharp. It stands on its position, so the ground doesn't hide its lower half.
    vec4 place = camera * vec4(worldPosition, 1.0);
    vec2 size = particle.size.xy;
    vec2 corner = round((place.xy * 0.5 + 0.5) * pictureSize) - vec2(floor(size.x / 2.0), 0.0) + side * size;
    gl_Position = vec4(corner / pictureSize * 2.0 - 1.0, place.z, 1.0);
}
