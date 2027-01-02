#version 450 core
// A shape where something is in front of it: one color, without light.
uniform vec4 hiddenColor;
layout(location = 0) out vec4 color;

void main() { color = hiddenColor; }
