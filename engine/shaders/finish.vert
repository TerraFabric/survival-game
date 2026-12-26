#version 450 core
// One triangle that covers the whole picture. It needs no data from C++.
void main() {
    vec2 corner = vec2(gl_VertexID % 2, gl_VertexID / 2) * 4.0 - 1.0; // (-1,-1) (3,-1) (-1,3)
    gl_Position = vec4(corner, 0.0, 1.0);
}
