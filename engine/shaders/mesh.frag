#version 450 core
// Runs once for each pixel a triangle covers.
layout(binding = 0) uniform sampler2D image; // white if it has no texture
layout(binding = 1) uniform sampler2D shadowMap;
uniform mat4 sunMatrix;
uniform vec3 toSun;
uniform vec3 sunLight;
uniform vec3 sunShade;
uniform float edgeLines; // 1 or 0
in vec3 worldPosition;
in vec3 worldNormal;
in vec3 surfaceColor;
in vec2 uv;
layout(location = 0) out vec4 color;
layout(location = 1) out vec4 normalOut; // for the edge lines

// Is something closer to the sun than this place? The same function is in quad.frag.
bool inShadow(vec3 position) {
    vec3 seen = (sunMatrix * vec4(position, 1.0)).xyz * 0.5 + 0.5; // xy: where in the shadow map, z: distance
    return texture(shadowMap, seen.xy).r < seen.z - 0.0005;        // the small gap stops surfaces shading themselves
}

void main() {
    // 1 when the surface faces the sun, 0 when the light only grazes it, below 0 when it faces away.
    vec3 normal = normalize(worldNormal);
    float facing = dot(normal, toSun);

    // Three steps: shade, half and full sun. smoothstep fades from one to the next over a short range,
    // or a turning shape would flash each time it passes a step.
    float sunlight = 0.5 * smoothstep(0.0, 0.15, facing) + 0.5 * smoothstep(0.5, 0.7, facing);
    if (facing > 0.0 && inShadow(worldPosition + normal * 0.05)) sunlight = 0.0;
    vec3 light = mix(sunShade, sunLight, sunlight);

    color = vec4(surfaceColor * texture(image, uv).rgb * light, 1.0);
    normalOut = vec4(normal * 0.5 + 0.5, edgeLines); // -1 to 1 becomes 0 to 1, so it fits in a texture
}
