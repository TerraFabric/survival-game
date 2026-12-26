#version 450 core
// Runs once for each pixel the sprite covers.
layout(binding = 0) uniform sampler2D image;
in vec2 uv;
out vec4 color;

void main() {
    color = texture(image, uv);
}
