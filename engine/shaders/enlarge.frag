#version 450 core
// Runs once for each pixel of the window, and picks its color from the small finished picture.
layout(binding = 0) uniform sampler2D picture; // it blends when we read between two of its pixels
uniform vec2 windowMiddle; // in window pixels
uniform float scale;       // how many window pixels one picture pixel covers
out vec4 color;

void main() {
    vec2 size = vec2(textureSize(picture, 0));
    vec2 place = (gl_FragCoord.xy - windowMiddle) / scale + size * 0.5; // where we are, in picture pixels

    // Read the exact middle of a picture pixel, so nothing blends. Only a window pixel that lies over the
    // border of two picture pixels gets a mix of both. With a whole scale, there are none of those.
    vec2 border = round(place);
    place = border + clamp((place - border) * scale, -0.5, 0.5);
    color = texture(picture, place / size);
}
