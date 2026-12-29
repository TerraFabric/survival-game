#version 450 core
// Runs once for each corner of each triangle.
layout(location = 0) in vec3 position;
layout(location = 1) in vec3 normal;
layout(location = 2) in vec3 color;
layout(location = 3) in float sway;     // how many pixels the wind can push this corner
layout(location = 4) in vec2 windPoint; // where it feels the wind
layout(location = 5) in vec2 texturePlace;
uniform mat4 model;  // from the shape's own space to the world: turn it, then move it
uniform mat4 camera; // from the world to the screen, or to the shadow map
uniform float windStrength;
uniform float windTime;
uniform vec2 origin; // the wind has to know where in the whole world this is, see renderer.h
uniform float pixel;     // the size of one pixel, in units
uniform float pixelDown; // the same on the ground from the top to the bottom of the screen, which looks shorter
uniform vec2 cameraRight; // on the ground, x and z: what is right and what is down on the screen
uniform vec2 cameraDown;
uniform float facesCamera; // 1 or 0
out vec3 worldPosition;
out vec3 worldNormal;
out vec3 surfaceColor;
out vec2 uv;
out vec3 ownPlace;

// How hard the wind blows at a place right now, from about -0.5 to 1.2. Two waves that travel
// over the field: a long slow one, and a short fast one so it doesn't look too regular.
float windAt(vec2 place) {
    float slow = sin(dot(place, vec2(0.55, 0.25)) - windTime * 1.6);
    float fast = sin(dot(place, vec2(1.7, -1.1)) - windTime * 3.1);
    return 0.35 + 0.6 * slow + 0.25 * fast;
}

void main() {
    worldPosition = (model * vec4(position, 1.0)).xyz;
    if (facesCamera > 0.5) { // from its root to the side, but to the side as we see it
        worldPosition = (model * vec4(windPoint.x, position.y, windPoint.y, 1.0)).xyz;
        worldPosition.xz += (position.x - windPoint.x) * cameraRight;
    }
    if (sway > 0.0) {
        vec2 place = (model * vec4(windPoint.x, 0.0, windPoint.y, 1.0)).xz + origin;
        // The wind blows towards x. Whole pixels on the screen keep it sharp.
        vec2 push = windAt(place) * windStrength * sway * pixel * vec2(cameraRight.x, cameraDown.x);
        worldPosition.xz += round(push.x / pixel) * pixel * cameraRight + round(push.y / pixelDown) * pixelDown * cameraDown;
    }
    worldNormal = mat3(model) * normal; // turned with the shape, but not moved
    surfaceColor = color;
    uv = texturePlace;
    ownPlace = position;
    gl_Position = camera * vec4(worldPosition, 1.0);
}
