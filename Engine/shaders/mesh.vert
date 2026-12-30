#version 450 core
layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec3 color;
layout(location = 3) in vec2 uv;
uniform mat4 model;  // from the shape's own space to the world
uniform mat4 camera; // from the world to the screen
out vec3 worldPosition;
out vec3 worldNormal;
out vec3 surfaceColor;
out vec2 texturePlace;

void main() {
    worldPosition = (model * vec4(position, 1.0)).xyz;
    worldNormal = mat3(model) * normal;
    surfaceColor = color;
    texturePlace = uv;
    gl_Position = camera * vec4(worldPosition, 1.0);
}
