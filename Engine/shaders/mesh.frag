#version 450 core
layout(binding = 0) uniform sampler2D image;     // white if the surface has no texture
layout(binding = 1) uniform sampler2D shadowMap; // how far the sunlight gets
layout(binding = 2) uniform sampler2DArray lightShadows; // how far the light of the lamps gets
uniform mat4 toShadowMap;
uniform float shadowPixel; // the size of a pixel of the shadow map, in units
uniform vec3 toSun;        // length 1
uniform vec3 sunLight;     // the color where the sun shines
uniform vec3 sunShade;     // and where it doesn't
uniform int lightCount;
uniform bool edgeLines;    // does this shape get them?
uniform bool keepsBrightness; // not darker outside of the field of view
uniform float highlight;   // how strong its bright outline is, 0 to 1
uniform vec4 tint;         // multiplied with its own colors. The last number is how solid it is

struct LightData { // the same as in DrawData.h
    vec3 position;
    float range; // where it ends
    vec3 color;
    float coneEnd;  // cosine of the angle from the middle of the cone to where it is dark
    vec3 direction; // length 1
    float coneFull; // and to where it is still at its full strength
    int firstMap;   // the layer in lightShadows, -1 without shadows
    int mapCount;   // 1, or 6 to look to all sides
    float mapPixel; // the size of a pixel of the map, in units, at a distance of 1
    float shadowAngle;
};
layout(std430, binding = 0) readonly buffer Lights { LightData lights[]; }; // as many as there are
layout(std430, binding = 1) readonly buffer LightMatrices { mat4 lightMatrices[]; }; // for each layer, from the world to the map

in vec3 worldPosition;
in vec3 worldNormal;
in vec3 surfaceColor;
in vec2 texturePlace;
layout(location = 0) out vec4 color;
layout(location = 1) out vec4 normalOut; // for the edge lines, see finish.frag

// Is something closer to the sun than this place?
bool inShadow(vec3 normal) {
    // A bit away from the surface, or it would put dots of shadow on itself.
    vec3 place = worldPosition + normal * max(0.05, 2.0 * shadowPixel) + toSun * 0.05;
    vec3 seen = (toShadowMap * vec4(place, 1.0)).xyz * 0.5 + 0.5; // xy: where in the map, z: distance
    return texture(shadowMap, seen.xy).r < seen.z;
}

// Which of the 6 maps around a light looks this way? The same order as in LightShadows.cpp.
int sideOf(vec3 way) {
    vec3 size = abs(way);
    if (size.x >= size.y && size.x >= size.z) return way.x > 0.0 ? 0 : 1;
    if (size.y >= size.z) return way.y > 0.0 ? 2 : 3;
    return way.z > 0.0 ? 4 : 5;
}

// Is something between this place and the light?
bool isBlocked(LightData light, vec3 normal) {
    // A bit away from the surface, as with the sun. Further from the light, a pixel of the map covers more.
    vec3 way = light.position - worldPosition;
    float far = length(way);
    vec3 place = worldPosition + normal * max(0.05, 2.0 * light.mapPixel * far) + way / far * (0.05 + 0.002 * far);

    int layer = light.firstMap;
    if (light.mapCount == 6) layer += sideOf(place - light.position);
    vec4 seen = lightMatrices[layer] * vec4(place, 1.0);
    if (seen.w <= 0.0) return false; // so close that we moved past the light
    vec3 map = seen.xyz / seen.w * 0.5 + 0.5; // xy: where in the map, z: distance
    return textureLod(lightShadows, vec3(map.xy, layer), 0.0).r < map.z;
}

// What the lamps and fires around here add.
vec3 lampLight(vec3 normal) {
    vec3 sum = vec3(0.0);
    for (int i = 0; i < lightCount; ++i) {
        vec3 way = lights[i].position - worldPosition;
        float near = 1.0 - length(way) / lights[i].range; // 1 at the light, 0 where it ends
        if (near <= 0.0) continue;

        // Five rings with a short fade between them, like the steps of the sunlight.
        float ring = near * 5.0;
        near = (floor(ring) + smoothstep(0.0, 0.3, fract(ring))) / 5.0;

        // Outside of the cone of a spot it is dark. A light without a cone has values that are always inside.
        way = normalize(way);
        near *= smoothstep(lights[i].coneEnd, lights[i].coneFull, dot(-way, lights[i].direction));

        if (near > 0.0 && lights[i].firstMap >= 0 && isBlocked(lights[i], normal)) continue;

        // What faces away gets nothing. What the light only grazes still gets most of it.
        sum += lights[i].color * near * smoothstep(-0.6, 0.2, dot(normal, way));
    }
    return sum;
}

void main() {
    // 1 when the surface faces the sun, 0 when the light only grazes it, below 0 when it faces away.
    vec3 normal = normalize(worldNormal);
    float facing = dot(normal, toSun);

    // Three steps of light: shade, half and full sun.
    float sunlight = 0.5 * smoothstep(0.0, 0.15, facing) + 0.5 * smoothstep(0.5, 0.7, facing);
    if (facing > 0.0 && inShadow(normal)) sunlight = 0.0;

    vec3 light = mix(sunShade, sunLight, sunlight);
    light += lampLight(normal) * (1.0 - 0.65 * min(dot(light, vec3(0.333)), 1.0)); // where the sun shines we hardly notice it

    vec3 own = surfaceColor * texture(image, texturePlace).rgb * tint.rgb;
    color = vec4(own * light, tint.a);
    // -1 to 1 becomes 0 to 1, so it fits in a texture. The last number:
    // 0 without lines, 0.6 with lines, up to 1 with a highlight too, and 0.55 with lines if it keeps its brightness.
    float lines = highlight > 0.0 ? 0.6 + 0.4 * highlight : keepsBrightness ? 0.55 : edgeLines ? 0.6 : 0.0;
    normalOut = vec4(normal * 0.5 + 0.5, lines);
}
