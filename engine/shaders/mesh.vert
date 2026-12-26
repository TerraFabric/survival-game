#version 450 core
// Runs once for each corner of each triangle.
layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec3 color;
layout(location = 3) in float sway;     // how many pixels the wind can push this corner
layout(location = 4) in vec2 windPoint; // where it feels the wind
uniform mat4 model;  // from the shape's own space to the world: turn it, then move it
uniform mat4 camera; // from the world to the screen, or to the shadow map
uniform float windStrength;
uniform float windTime;
uniform float pixel; // the size of one pixel, in units
out vec3 worldPosition;
out vec3 worldNormal;
out vec3 surfaceColor;

// How hard the wind blows at a place right now, from about -0.5 to 1.2. Two waves that travel
// over the field: a long slow one, and a short fast one so it doesn't look too regular.
float windAt(vec2 place) {
    float slow = sin(dot(place, vec2(0.55, 0.25)) - windTime * 1.6);
    float fast = sin(dot(place, vec2(1.7, -1.1)) - windTime * 3.1);
    return 0.35 + 0.6 * slow + 0.25 * fast;
}

void main() {
    worldPosition = (model * vec4(position, 1.0)).xyz;
    if (sway > 0.0) {
        vec2 place = (model * vec4(windPoint.x, 0.0, windPoint.y, 1.0)).xz;
        worldPosition.x += round(windAt(place) * windStrength * sway) * pixel; // whole pixels keep it sharp
    }
    worldNormal = mat3(model) * normal; // turned with the shape, but not moved
    surfaceColor = color;
    gl_Position = camera * vec4(worldPosition, 1.0);
}
