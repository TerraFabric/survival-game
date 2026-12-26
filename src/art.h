// All placeholder art. Swap this file for a PNG loader when real art exists:
// the rest of the demo only needs the two layer textures and the atlas rects.
#pragma once
#include "renderer.h"

constexpr int kWorldW = 1100;
constexpr int kWorldH = 390;
constexpr float kRidge = 185; // world y where the near field starts

struct Art {
    Texture farField, ground, atlas;

    Rect wheel, tower, tree, scarecrow, blade, blob, pixel, rock, post;
    Rect idle, walk[4];
    std::vector<Rect> bushes;       // green, in the field
    std::vector<Rect> ridgeBushes;  // blue-green, along the ridge
    std::vector<Rect> foreground;   // near-black, closest to the camera
    std::vector<Rect> grass[5];     // [shade][variant], matches the ground colors
    std::vector<Rect> flowers;
};

Art paintArt();
float grassShade(float x, float y); // 0 dark .. 1 light, shared by ground and tufts
float pathDistance(float x, float y); // below 1 is on the path
