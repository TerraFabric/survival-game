#version 450 core
// Runs 4 times per quad, once for each corner.
struct Quad { vec4 corner; vec4 right; vec4 down; }; // the w of right and down: how often the image repeats
layout(std430, binding = 0) readonly buffer Quads { Quad quads[]; };
uniform mat4 camera;
out vec3 worldPosition;
out vec2 uv;

void main() {
    Quad quad = quads[gl_InstanceID];
    vec2 side = vec2(gl_VertexID % 2, gl_VertexID / 2); // (0,0) (1,0) (0,1) (1,1)
    uv = side * vec2(quad.right.w, quad.down.w);

    worldPosition = quad.corner.xyz + side.x * quad.right.xyz + side.y * quad.down.xyz;
    gl_Position = camera * vec4(worldPosition, 1.0);
}
