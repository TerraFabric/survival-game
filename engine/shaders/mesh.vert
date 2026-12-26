#version 450 core
// Runs once for each corner of each triangle.
layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec3 color;
uniform mat4 model;  // from the shape's own space to the world: turn it, then move it
uniform mat4 camera; // from the world to the screen, or to the shadow map
out vec3 worldPosition;
out vec3 worldNormal;
out vec3 surfaceColor;

void main() {
    worldPosition = (model * vec4(position, 1.0)).xyz;
    worldNormal = mat3(model) * normal; // turned with the shape, but not moved
    surfaceColor = color;
    gl_Position = camera * vec4(worldPosition, 1.0);
}
