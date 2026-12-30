#version 450 core
// The image is white where something is, so multiplying gives it the color.
layout(binding = 0) uniform sampler2D letters;
in vec2 imagePixel;
flat in vec4 quadColor;
out vec4 color;

void main() {
    color = quadColor * texelFetch(letters, ivec2(imagePixel), 0);
}