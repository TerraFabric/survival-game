#version 450 core
// Runs once for each pixel of the finished picture, and compares it with its 4 neighbors.
layout(binding = 0) uniform sampler2D picture;
layout(binding = 1) uniform sampler2D normals; // alpha is 1 on models with edge lines, 0 on everything else
layout(binding = 2) uniform sampler2D depth;
layout(binding = 3) uniform sampler2D marks; // above 0 on what gets a bright outline
uniform vec3 fogColor;
uniform float targetDepth; // of what the camera follows, the fog is measured from there
uniform float fogStart;
uniform float fogEnd;
uniform float fogStrength;
uniform vec3 lineSide;   // up and right on the screen, in the world
uniform mat4 toWorld;    // from the screen back to the world
uniform vec2 sightFrom;  // where the player is: x and z
uniform vec2 sightWay;   // the direction he looks, with length 1
uniform float sightWidth; // an angle, from the left to the right side of what he sees
uniform float sightNear;
uniform vec3 sightColor;
uniform float sightStrength;
out vec4 color;

const float cameraRange = 100.0; // the far distance in camera.cpp, to turn depth into units
const float jump = 0.25;         // units between two pixels that count as a gap, not a slope
const float dark = 0.45;
const float bright = 1.35;
const vec3 highlight = vec3(1.0, 0.86, 0.45); // the bright outline

// How much of this place he doesn't see: 0 is clear, 1 is all in the fog.
float unseen(vec2 place) {
    vec2 way = place - sightFrom;
    float far = length(way);
    float angle = acos(clamp(dot(way / max(far, 0.001), sightWay), -1.0, 1.0)); // between this place and where he looks
    float side = smoothstep(sightWidth * 0.5 - 0.15, sightWidth * 0.5 + 0.15, angle); // soft sides
    return side * smoothstep(sightNear, sightNear + 1.2, far);
}

void main() {
    ivec2 here = ivec2(gl_FragCoord.xy);
    ivec2 last = textureSize(picture, 0) - 1;
    vec4 normal = texelFetch(normals, here, 0) * 2.0 - 1.0;
    float myDistance = texelFetch(depth, here, 0).r * cameraRange;

    bool outline = false, ridge = false;
    float nextToMark = 0.0;
    const ivec2 sides[] = ivec2[](ivec2(1, 0), ivec2(-1, 0), ivec2(0, 1), ivec2(0, -1));
    for (int i = 0; i < 4; ++i) {
        ivec2 there = clamp(here + sides[i], ivec2(0), last);
        vec4 otherNormal = texelFetch(normals, there, 0) * 2.0 - 1.0;
        float otherDistance = texelFetch(depth, there, 0).r * cameraRange;
        nextToMark = max(nextToMark, texelFetch(marks, there, 0).r);

        // A neighbor with edge lines is well in front of us: we are just outside its outline.
        if (otherNormal.a > 0.0 && myDistance - otherDistance > jump) outline = true;

        // Two sides of a model meet here. Only the side facing more up and right gets the line,
        // or it would be two pixels wide.
        bool bothHaveLines = normal.a > 0.0 && otherNormal.a > 0.0;
        if (bothHaveLines && abs(myDistance - otherDistance) < jump
            && dot(normal.xyz - otherNormal.xyz, lineSide) > 0.1) ridge = true;
    }

    // Change the pixel's own color, so the lines fit whatever they are on.
    color = texelFetch(picture, here, 0);
    if (outline) color.rgb *= dark;
    else if (ridge) color.rgb *= bright;

    // Fog comes after the lines, so they fade too. 0 at its start, 1 at its end.
    float fog = clamp((myDistance - targetDepth * cameraRange - fogStart) / (fogEnd - fogStart), 0.0, 1.0);
    color.rgb = mix(color.rgb, fogColor, fog * fogStrength);

    // Where he doesn't look. The pixel and its depth together say which place in the world we see here.
    vec3 screen = vec3(gl_FragCoord.xy / vec2(textureSize(picture, 0)), texelFetch(depth, here, 0).r) * 2.0 - 1.0;
    vec3 place = (toWorld * vec4(screen, 1.0)).xyz;
    color.rgb = mix(color.rgb, sightColor, unseen(place.xz) * sightStrength);

    // Just outside of something marked. After the fog, so it is always clear.
    if (texelFetch(marks, here, 0).r == 0.0) color.rgb = mix(color.rgb, highlight, nextToMark);
}
