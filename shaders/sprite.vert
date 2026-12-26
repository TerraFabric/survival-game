#version 330 core
// Every sprite and layer goes through here.
// Positions are in low-res screen pixels, y pointing down.
layout(location = 0) in vec2 aPos;
layout(location = 1) in vec2 aUV;   // in texels
layout(location = 2) in vec4 aTint;
layout(location = 3) in vec3 aFx;   // x: sway in pixels, y: sway phase, z: fog

uniform sampler2D uTexture;
uniform vec2 uView;
uniform float uTime;

out vec2 vUV;
out vec4 vTint;
out float vFog;

void main() {
    // TECHNIQUE 5: only the top corners get a sway amount, so the sprite shears
    // around its base. The phase comes from world x, so gusts cross the field.
    float wind = 0.6 * sin(uTime * 1.7 - aFx.y) + 0.4 * sin(uTime * 3.1 - aFx.y * 2.3);
    vec2 p = aPos + vec2(aFx.x * wind, 0.0);

    gl_Position = vec4(p.x / uView.x * 2.0 - 1.0, 1.0 - p.y / uView.y * 2.0, 0.0, 1.0);
    vUV = aUV / vec2(textureSize(uTexture, 0));
    vTint = aTint;
    vFog = aFx.z;
}
