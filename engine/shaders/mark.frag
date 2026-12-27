#version 450 core
// Marks the pixels of a shape that gets a bright outline. finish.frag draws it around them.
uniform float strength; // 0 can't be seen, 1 is the brightest
out float mark;
void main() { mark = strength; }
