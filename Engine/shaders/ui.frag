#version 450 core
// The letters of the engine, or an image of the game. The letters are white, so multiplying gives them the color.
layout(binding = 0) uniform sampler2D image;
in vec2 imagePixel;
flat in vec4 quadColor;
out vec4 color;

void main() {
    color = quadColor * texelFetch(image, ivec2(imagePixel), 0);
}
