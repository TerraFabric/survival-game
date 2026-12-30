#version 450 core
// A box without a vertex buffer: 6 sides of 6 corners. Mesh replaces this in the next step.
uniform mat4 model;
uniform mat4 camera;
out vec3 worldNormal;

void main() {
    int side = gl_VertexID / 6;
    vec2 corner = vec2[](vec2(-1, -1), vec2(1, -1), vec2(1, 1), vec2(-1, -1), vec2(1, 1), vec2(-1, 1))[gl_VertexID % 6];
    vec3 place = vec3(corner, side % 2 == 0 ? 1.0 : -1.0);
    vec3 normal = vec3(0.0, 0.0, place.z);
    if (side / 2 == 1) { place = place.zxy; normal = normal.zxy; }
    if (side / 2 == 2) { place = place.yzx; normal = normal.yzx; }
    worldNormal = mat3(model) * normal;
    gl_Position = camera * model * vec4(place * 0.5, 1.0);
}
