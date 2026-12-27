#version 450 core
// The art and the letters. Those and boxes are white in the image, so there the tint is the color.
layout(binding = 0) uniform sampler2D image;
in vec2 imagePixel;
flat in vec4 quadColor;
out vec4 color;
void main() { color = quadColor * texelFetch(image, ivec2(imagePixel), 0); }
