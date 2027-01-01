#version 450 core
// Runs once for each pixel of the small picture, and compares it with its 4 neighbors to find the edges.
layout(binding = 0) uniform sampler2D picture;
layout(binding = 1) uniform sampler2D normals; // alpha is 0 without edge lines, 0.6 with them, and up to 1 with a highlight, see mesh.frag
layout(binding = 2) uniform sampler2D depth;
layout(binding = 3) uniform sampler2D brightness; // of each place in the world, seen from above
uniform bool hasBrightness;
uniform mat4 toWorld;          // from the screen to the world
uniform vec2 brightnessCorner; // where it starts in the world, x and z
uniform vec2 brightnessSize;   // in units
uniform float nearPlane;
uniform float farPlane;
uniform bool perspective;
uniform float pixelSize; // in units. With perspective: at a distance of 1
uniform vec3 lineSide;   // up and right on the screen, in the world
uniform vec3 fogColor;
uniform float fogStart;    // in units from the camera
uniform float fogEnd;
uniform float fogStrength; // 0 without fog
out vec4 color;

const float smallestJump = 0.25; // units between two pixels that count as a gap, not a slope
const float dark = 0.45;
const float bright = 1.35;
const vec3 highlightColor = vec3(1.0, 0.86, 0.45);

// How strong the bright outline around this pixel is, from the alpha of its normal.
float getHighlight(float alpha) { return clamp((alpha - 0.61) / 0.39, 0.0, 1.0); }

// From a depth, 0 at the near plane and 1 at the far plane, to units from the camera.
float toDistance(float d) {
    if (perspective) return nearPlane * farPlane / (farPlane - d * (farPlane - nearPlane));
    return nearPlane + d * (farPlane - nearPlane);
}

void main() {
    ivec2 here = ivec2(gl_FragCoord.xy);
    ivec2 last = textureSize(picture, 0) - 1;
    vec4 normal = texelFetch(normals, here, 0);
    float myHighlight = getHighlight(normal.a);
    normal = normal * 2.0 - 1.0; // now alpha is above 0 with edge lines
    float myDepth = texelFetch(depth, here, 0).r;
    float myDistance = toDistance(myDepth);

    bool outline = false, ridge = false;
    float nextToHighlight = 0.0;
    const ivec2 sides[] = ivec2[](ivec2(1, 0), ivec2(-1, 0), ivec2(0, 1), ivec2(0, -1));
    for (int i = 0; i < 4; ++i) {
        ivec2 there = clamp(here + sides[i], ivec2(0), last);
        vec4 otherNormal = texelFetch(normals, there, 0);
        nextToHighlight = max(nextToHighlight, getHighlight(otherNormal.a));
        otherNormal = otherNormal * 2.0 - 1.0;
        float otherDistance = toDistance(texelFetch(depth, there, 0).r);

        // Far away or zoomed out, a pixel covers more, so a slope makes larger steps from pixel to pixel.
        float closest = min(myDistance, otherDistance);
        float jump = max(smallestJump, 4.0 * pixelSize * (perspective ? closest : 1.0));

        // Where the neighbor would be if our surface went on. On a flat surface the depth changes by the same amount
        // with each pixel, so the pixel on the other side of us tells. If that is another surface, we don't know.
        ivec2 behind = clamp(here - sides[i], ivec2(0), last);
        vec3 behindNormal = texelFetch(normals, behind, 0).xyz * 2.0 - 1.0;
        float expected = myDistance;
        if (distance(normal.xyz, behindNormal) < 0.05)
            expected = min(expected, toDistance(clamp(2.0 * myDepth - texelFetch(depth, behind, 0).r, 0.0, 1.0)));

        // A neighbor with edge lines is well in front of that: we are just outside its outline.
        if (otherNormal.a > 0.0 && expected - otherDistance > jump) outline = true;

        // Two sides of a shape meet here. Only the side that faces more up and right gets the line,
        // or it would be two pixels wide.
        bool bothHaveLines = normal.a > 0.0 && otherNormal.a > 0.0;
        if (bothHaveLines && abs(myDistance - otherDistance) < jump
            && dot(normal.xyz - otherNormal.xyz, lineSide) > 0.1) ridge = true;
    }

    // Change the pixel's own color, so the lines fit whatever they are on.
    color = texelFetch(picture, here, 0);
    if (outline) color.rgb *= dark;
    else if (ridge) color.rgb *= bright;

    if (hasBrightness) {
        vec2 onScreen = (gl_FragCoord.xy / vec2(textureSize(picture, 0))) * 2.0 - 1.0;
        vec4 place = toWorld * vec4(onScreen, myDepth * 2.0 - 1.0, 1.0);
        color.rgb *= texture(brightness, (place.xz / place.w - brightnessCorner) / brightnessSize).r;
    }

    // After the lines, so they fade too. 0 at its start, 1 at its end.
    float fog = clamp((myDistance - fogStart) / (fogEnd - fogStart), 0.0, 1.0);
    color.rgb = mix(color.rgb, fogColor, fog * fogStrength);

    // Just outside of something with a highlight. After the fog, so it is always clear.
    if (myHighlight == 0.0) color.rgb = mix(color.rgb, highlightColor, nextToHighlight);
}