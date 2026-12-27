#version 450 core
// Runs 4 times per rectangle of the UI, once for each corner.
struct Quad { vec2 position; vec2 size; vec4 color; vec2 imagePosition; vec2 imageSize; };
layout(std430, binding = 0) readonly buffer Quads { Quad quads[]; };
uniform vec2 pixel; // the size of one UI pixel on the screen
out vec2 imagePixel;
flat out vec4 quadColor;

void main() {
    Quad quad = quads[gl_InstanceID];
    vec2 side = vec2(gl_VertexID % 2, gl_VertexID / 2); // (0,0) (1,0) (0,1) (1,1)
    imagePixel = quad.imagePosition + side * quad.imageSize;
    quadColor = quad.color;

    vec2 place = (quad.position + side * quad.size) * pixel; // from the top left corner
    gl_Position = vec4(place.x - 1.0, 1.0 - place.y, 0.0, 1.0);
}
