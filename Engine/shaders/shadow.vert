#version 450 core
layout(location = 0) in vec3 position;
uniform mat4 model;     // from the shape's own space to the world
uniform mat4 shadowMap; // from the world to the shadow map

void main() {
    gl_Position = shadowMap * model * vec4(position, 1.0);
}
