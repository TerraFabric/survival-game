#version 450 core
layout(binding = 0) uniform sampler2D image;
in vec3 cornerColor;
in vec2 imagePlace;
out vec4 color;
void main() { color = vec4(cornerColor * texture(image, imagePlace).rgb, 1.0); }
