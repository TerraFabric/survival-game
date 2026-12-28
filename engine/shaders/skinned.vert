#version 450 core
// Like mesh.vert, but for shapes with a skeleton: every corner follows up to 4 bones.
layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec3 color;
layout(location = 3) in uvec4 bone;   // which bones
layout(location = 4) in vec4 weight;  // how much it follows each
layout(location = 5) in vec2 texturePlace;
layout(std430, binding = 1) readonly buffer Bones { mat4 bones[]; };
uniform mat4 model;  // from the shape's own space to the world: turn it, then move it
uniform mat4 camera; // from the world to the screen, or to the shadow map
out vec3 worldPosition;
out vec3 worldNormal;
out vec3 surfaceColor;
out vec2 uv;
out vec3 ownPlace;

void main() {
    // An elbow follows the upper and the lower arm a bit, so it bends instead of breaking.
    mat4 move = weight.x * bones[bone.x] + weight.y * bones[bone.y] + weight.z * bones[bone.z] + weight.w * bones[bone.w];

    worldPosition = (model * move * vec4(position, 1.0)).xyz;
    worldNormal = mat3(model) * mat3(move) * normal;
    surfaceColor = color;
    uv = texturePlace;
    ownPlace = position; // before it moves, so stains stay where they are
    gl_Position = camera * vec4(worldPosition, 1.0);
}
