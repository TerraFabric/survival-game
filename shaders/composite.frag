#version 330 core
// TECHNIQUE 4b: scene x light, then blue fog on whatever is far away.
in vec2 vUV;
uniform sampler2D uScene;
uniform sampler2D uLight;
uniform int uEnabled;
out vec4 outColor;

const vec3 FOG_TOP = vec3(0.30, 0.47, 0.66);
const vec3 FOG_LOW = vec3(0.33, 0.48, 0.55);

void main() {
    vec4 scene = texture(uScene, vUV);
    vec3 color = scene.rgb;
    if (uEnabled == 1) {
        color *= texture(uLight, vUV).rgb;
        vec3 fog = mix(FOG_LOW, FOG_TOP, smoothstep(0.55, 1.0, vUV.y));
        color = mix(color, fog, scene.a);
    }
    outColor = vec4(color, 1.0);
}
