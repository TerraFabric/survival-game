#version 450 core
// Runs once for each pixel a triangle covers.
layout(binding = 0) uniform sampler2D image; // white if it has no texture
layout(binding = 1) uniform sampler2D shadowMap;
uniform mat4 sunMatrix;
uniform vec3 toSun;
uniform vec3 sunLight;
uniform vec3 sunShade;
uniform vec4 lights[16]; // where, and how far each reaches. As many as mostLights in renderer.cpp
uniform vec3 lightColors[16];
uniform float lightCount;
uniform float edgeLines; // 1 or 0
uniform float visibleTo; // the height in the world where it is cut off
uniform float solid = 1.0; // less for glass, which we see through
uniform vec3 tint = vec3(1.0); // these three are only set for shapes with a skeleton, see ShownPart
uniform float dirt = 0.0;
uniform float blood = 0.0;
in vec3 worldPosition;
in vec3 worldNormal;
in vec3 surfaceColor;
in vec2 uv;
in vec3 ownPlace; // on the shape itself
layout(location = 0) out vec4 color;
layout(location = 1) out vec4 normalOut; // for the edge lines

// Is something closer to the sun than this place? The same function is in quad.frag.
bool inShadow(vec3 position) {
    vec3 seen = (sunMatrix * vec4(position, 1.0)).xyz * 0.5 + 0.5; // xy: where in the shadow map, z: distance
    return texture(shadowMap, seen.xy).r < seen.z - 0.0005;        // the small gap stops surfaces shading themselves
}

// What the fires and lamps around here add. Position: of this pixel in the world. The same function is in mesh.frag, quad.frag and particle.frag.
vec3 lampLight(vec3 position, vec3 normal) {
    vec3 sum = vec3(0.0);
    for (int i = 0; i < int(lightCount); ++i) {
        vec3 way = lights[i].xyz - position;
        float near = 1.0 - length(way) / lights[i].w; // 1 at the light, 0 where it ends
        if (near <= 0.0) continue;
        // Rings with a short fade between them, like the steps of the sunlight in mesh.frag.
        float ring = near * 5.0;
        near = (floor(ring) + smoothstep(0.0, 0.3, fract(ring))) / 5.0;
        // What faces away gets nothing. What the light only grazes gets most of it, so grass is as bright as the ground.
        sum += lightColors[i] * near * smoothstep(-0.6, 0.2, dot(normal, normalize(way)));
    }
    return sum;
}

float randomAt(vec3 cell) { return fract(sin(dot(cell, vec3(12.99, 78.23, 37.72))) * 43758.5); }

// Is there a stain here? Large blocks with small ones at their edges. There are more of them with a higher amount, from 0 to 1.
bool isStained(float amount, float kind) {
    vec3 place = ownPlace + kind; // other places for each kind
    float value = 0.7 * randomAt(floor(place / 0.10)) + 0.3 * randomAt(floor(place / 0.04));
    return value < 0.75 * amount;
}

void main() {
    if (worldPosition.y > visibleTo) discard;

    // 1 when the surface faces the sun, 0 when the light only grazes it, below 0 when it faces away.
    vec3 normal = normalize(worldNormal);
    float facing = dot(normal, toSun);

    // Three steps: shade, half and full sun. smoothstep fades from one to the next over a short range,
    // or a turning shape would flash each time it passes a step.
    float sunlight = 0.5 * smoothstep(0.0, 0.15, facing) + 0.5 * smoothstep(0.5, 0.7, facing);
    if (facing > 0.0 && inShadow(worldPosition + normal * 0.05)) sunlight = 0.0;
    vec3 light = mix(sunShade, sunLight, sunlight);

    light += lampLight(worldPosition, normal) * (1.0 - 0.65 * min(dot(light, vec3(0.333)), 1.0)); // in the sun we hardly notice it

    vec3 own = surfaceColor * texture(image, uv).rgb * tint;
    if (isStained(dirt, 0.0)) own = mix(own, vec3(0.25, 0.18, 0.11), 0.6);
    if (isStained(blood, 5.0)) own = mix(own, vec3(0.36, 0.05, 0.05), 0.85);
    color = vec4(own * light, solid);
    normalOut = vec4(normal * 0.5 + 0.5, edgeLines); // -1 to 1 becomes 0 to 1, so it fits in a texture
    if (visibleTo < 900.0 && !gl_FrontFacing) { // we look into something that is cut off: make it look solid
        color = vec4(0.09, 0.07, 0.06, 1.0);
        normalOut = vec4(0.5, 1.0, 0.5, edgeLines); // up, like the side of a cut
    }
}
