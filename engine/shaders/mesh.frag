#version 450 core
// Runs once for each pixel a triangle covers.
in vec3 worldNormal;
in vec3 surfaceColor;
out vec4 color;

const vec3 toSun = normalize(vec3(0.6, 1.0, 0.35)); // high up, to the right and a little towards us

void main() {
    // 1 when the surface faces the sun, 0 when the light only grazes it, below 0 when it faces away.
    float facing = dot(normalize(worldNormal), toSun);

    // Three fixed steps instead of a smooth change. The shade is a little blue.
    vec3 light = vec3(0.50, 0.55, 0.68);
    if (facing > 0.0) light = vec3(0.80, 0.80, 0.82);
    if (facing > 0.6) light = vec3(1.10, 1.07, 1.00);

    color = vec4(surfaceColor * light, 1.0);
}
