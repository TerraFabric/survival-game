#version 450 core
// For shapes that aren't really there yet, such as a blueprint: see-through, and mostly in one color.
layout(binding = 0) uniform sampler2D image; // white if it has no texture
in vec3 worldNormal;
in vec3 surfaceColor;
in vec2 uv;
layout(location = 0) out vec4 color;
uniform vec4 tint; // the last number: 0 can't be seen, 1 hides what is behind it
void main() {
    float light = 0.75 + 0.25 * normalize(worldNormal).y + 0.15 * normalize(worldNormal).z; // so the sides look different
    color = vec4(mix(surfaceColor * texture(image, uv).rgb, tint.rgb, 0.7) * light, tint.a);
}
