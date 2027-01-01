#version 450 core
// Runs 4 times for each rectangle of the interface, once for each corner.
struct Quad {
    vec2 position;
    vec2 size;
    vec4 color;
    vec2 imagePosition;
    vec2 imageSize;
};
layout(std430, binding = 0) readonly buffer Quads { Quad quads[]; }; // must match UiQuad

uniform vec2 pixelSize; // of one pixel of the interface, on a screen from -1 to 1
out vec2 imagePixel;
flat out vec4 quadColor;

void main() {
    Quad quad = quads[gl_InstanceID];
    vec2 corner = vec2(gl_VertexID % 2, gl_VertexID / 2); // (0,0) (1,0) (0,1) (1,1)
    imagePixel = quad.imagePosition + corner * quad.imageSize;
    quadColor = quad.color;

    vec2 place = (quad.position + corner * quad.size) * pixelSize; // from the top left corner
    gl_Position = vec4(place.x - 1.0, 1.0 - place.y, 0.0, 1.0);
}