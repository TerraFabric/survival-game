#version 450 core
// The font image only says where there is ink. The color comes from C++.
layout(binding = 0) uniform sampler2D fontImage;
in vec2 fontPixel;
flat in vec4 quadColor;
out vec4 color;
void main() { color = vec4(quadColor.rgb, quadColor.a * texelFetch(fontImage, ivec2(fontPixel), 0).r); }
