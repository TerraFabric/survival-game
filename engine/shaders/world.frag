#version 450 core
// Runs once for each pixel the quad covers.
layout(binding = 0) uniform sampler2D image;
in vec2 uv;
out vec4 color;

void main() {
    color = texture(image, uv);
    if (color.a < 0.5) discard; // otherwise the see-through parts would hide what is behind them
}
