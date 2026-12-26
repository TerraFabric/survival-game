#version 330 core
in vec2 vUV;
in vec4 vTint;
in float vFog;

uniform sampler2D uTexture;
uniform int uShadowPass;

out vec4 outColor;

// 4x4 ordered dither: see-through sprites without blending, in keeping with the pixels.
float ditherLimit() {
    const float m[16] = float[](0.0, 8.0, 2.0, 10.0, 12.0, 4.0, 14.0, 6.0,
                                3.0, 11.0, 1.0, 9.0, 15.0, 7.0, 13.0, 5.0);
    ivec2 p = ivec2(gl_FragCoord.xy) % 4;
    return (m[p.y * 4 + p.x] + 0.5) / 16.0;
}

void main() {
    vec4 c = texture(uTexture, vUV);
    if (c.a < 0.5) discard; // hard pixel edges, no blending
    if (uShadowPass == 0 && vTint.a < ditherLimit()) discard;
    // The scene's alpha channel is free, so it carries "how foggy is this pixel"
    // to composite.frag. Shadows blend instead and leave that channel alone.
    outColor = vec4(c.rgb * vTint.rgb, uShadowPass == 1 ? vTint.a : vFog);
}
