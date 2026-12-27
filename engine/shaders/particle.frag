#version 450 core
// Runs once for each pixel a particle covers.
layout(binding = 1) uniform sampler2D shadowMap;
uniform mat4 sunMatrix;
uniform vec3 sunLight;
uniform vec3 sunShade;
in vec3 worldPosition;
in vec4 particleColor;
layout(location = 0) out vec4 color;

// Is something closer to the sun than this place? The same function is in mesh.frag.
bool inShadow(vec3 position) {
    vec3 seen = (sunMatrix * vec4(position, 1.0)).xyz * 0.5 + 0.5; // xy: where in the shadow map, z: distance
    return texture(shadowMap, seen.xy).r < seen.z - 0.0005;        // the small gap stops surfaces shading themselves
}

void main() {
    color = particleColor;
    color.rgb *= inShadow(worldPosition) ? sunShade : sunLight;
}
