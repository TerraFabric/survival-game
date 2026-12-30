#version 450 core
in vec3 worldNormal;
out vec4 color;

void main() {
    // Three steps of light, as on main.
    float facing = dot(normalize(worldNormal), normalize(vec3(0.6, 1.0, 0.35)));
    float sunlight = 0.5 * smoothstep(0.0, 0.15, facing) + 0.5 * smoothstep(0.5, 0.7, facing);
    color = vec4(vec3(0.55, 0.40, 0.25) * mix(vec3(0.50, 0.55, 0.68), vec3(1.10, 1.07, 1.00), sunlight), 1.0);
}
