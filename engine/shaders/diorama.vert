#version 450 core
layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec3 color;
layout(location = 5) in vec2 uv;
uniform mat4 camera;
uniform vec3 place; // from what the camera looks at
out vec3 cornerColor;
out vec2 imagePlace;

void main() {
    // Each side of a box gets another brightness. What faces up keeps its color.
    float light = 0.7 + 0.3 * dot(normal, vec3(0.5, 1.0, 0.2));
    cornerColor = color * light;
    imagePlace = uv;
    gl_Position = camera * vec4(position + place, 1.0);
}
