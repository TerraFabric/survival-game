#version 450 core
// Runs once for each pixel the quad covers.
layout(binding = 0) uniform sampler2D image;
layout(binding = 1) uniform sampler2D shadowMap;
uniform mat4 sunMatrix;
uniform vec3 sunLight;
uniform vec3 sunShade;
uniform vec4 lights[16]; // where, and how far each reaches. As many as mostLights in renderer.cpp
uniform vec3 lightColors[16];
uniform float lightCount;
in vec3 worldPosition;
in vec2 uv;
layout(location = 0) out vec4 color;
layout(location = 1) out vec4 normalOut; // for the edge lines

// Is something closer to the sun than this place? The same function is in mesh.frag.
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

void main() {
    color = texture(image, uv);
    if (color.a < 0.5) discard; // otherwise the see-through parts would hide what is behind them
    vec3 light = inShadow(worldPosition) ? sunShade : sunLight;
    light += lampLight(worldPosition, vec3(0.0, 1.0, 0.0)) * (1.0 - 0.65 * min(dot(light, vec3(0.333)), 1.0)); // in the sun we hardly notice it
    color.rgb *= light;
    normalOut = vec4(0.0); // no lines on the ground or a sprite
}
