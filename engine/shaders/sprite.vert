#version 450 core
// Runs 4 times per sprite, once for each corner.
struct Sprite { vec2 position; vec2 size; };
layout(std430, binding = 0) readonly buffer Sprites { Sprite sprites[]; };
uniform vec2 pictureSize;
out vec2 uv;

void main() {
    Sprite sprite = sprites[gl_InstanceID];
    uv = vec2(gl_VertexID % 2, gl_VertexID / 2); // (0,0) (1,0) (0,1) (1,1)
    vec2 pixel = sprite.position + uv * sprite.size;

    // OpenGL wants -1 to 1 with y pointing up. We use pixels with y pointing down.
    vec2 place = pixel / pictureSize * 2.0 - 1.0;
    gl_Position = vec4(place.x, -place.y, 0.0, 1.0);
}
