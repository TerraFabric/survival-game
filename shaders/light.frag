#version 330 core
// TECHNIQUE 4a: the light map. Drawn at a quarter of the low resolution, then
// multiplied over the scene. 1.0 leaves a color as painted.
in vec2 vUV;
uniform vec2 uCamera;
uniform vec2 uView;
uniform float uTime;
uniform vec4 uSun[4]; // sunlit clearings in world space: center x, y, radius x, y
out vec4 outColor;

const vec3 COOL = vec3(0.72, 0.84, 0.98);
const vec3 WARM = vec3(1.08, 1.04, 0.90);

float hash(vec2 p) { return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453); }
float noise(vec2 p) {
    vec2 i = floor(p), f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    return mix(mix(hash(i), hash(i + vec2(1, 0)), f.x),
               mix(hash(i + vec2(0, 1)), hash(i + vec2(1, 1)), f.x), f.y);
}

void main() {
    vec2 screen = vec2(vUV.x, 1.0 - vUV.y);
    vec2 world = uCamera + screen * uView;

    float sun = 0.0;
    for (int i = 0; i < 4; ++i) {
        vec2 d = (world - uSun[i].xy) / uSun[i].zw;
        d += (noise(world * 0.03) - 0.5) * 0.5; // ragged edge
        sun = max(sun, 1.0 - smoothstep(0.35, 1.15, length(d)));
    }
    // Slow cloud shadows.
    vec2 c = world * vec2(0.007, 0.013) + vec2(-uTime * 0.035, uTime * 0.01);
    float clouds = 0.65 * noise(c) + 0.35 * noise(c * 2.3);
    sun *= mix(0.55, 1.0, smoothstep(0.32, 0.55, clouds));

    vec3 light = mix(COOL, WARM, sun);
    light *= mix(1.0, 0.60, smoothstep(0.70, 1.05, screen.y)); // foreground falls into shade
    outColor = vec4(light, 1.0);
}
