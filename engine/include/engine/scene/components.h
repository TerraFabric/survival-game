#pragma once

class Texture;

// Components are plain data. An entity is whatever components you give it.

struct Transform {
    float x = 0, y = 0;
};

struct Sprite {
    const Texture* texture = nullptr; // owned by the scene
};
