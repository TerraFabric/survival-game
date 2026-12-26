#version 330 core
// TECHNIQUE 6: color grading with a 16x16x16 lookup table, plus a vignette.
in vec2 vUV;
uniform sampler2D uScene;
uniform sampler3D uLut;
uniform int uEnabled;
out vec4 outColor;

void main() {
    vec3 color = clamp(texture(uScene, vUV).rgb, 0.0, 1.0);
    if (uEnabled == 1) {
        color = texture(uLut, color * (15.0 / 16.0) + 0.5 / 16.0).rgb; // sample texel centers
        vec2 d = (vUV - 0.5) * vec2(1.15, 1.0);
        color *= 1.0 - 0.45 * smoothstep(0.38, 0.88, length(d));
    }
    outColor = vec4(color, 1.0);
}
