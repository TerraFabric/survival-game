#version 450 core
// One flat color, for the parts of a character that are behind something.
layout(location = 0) out vec4 color;
void main() { color = vec4(0.50, 0.62, 0.80, 0.55); } // the last number: 0 can't be seen, 1 hides what is in front
