#pragma once
#include <glm/glm.hpp>
#include <string>
#include <vector>

// An image in normal memory, where our code can read its pixels.
struct Image {
    Image(int width, int height) : width(width), height(height), pixels(size_t(width) * height) {}
    explicit Image(const std::string& pngPath);
    Image(const void* png, size_t size); // a PNG file that is already in memory
    glm::vec3 color(int x, int y) const; // 0 to 1, from the top left

    int width = 0, height = 0;
    std::vector<glm::u8vec4> pixels; // red, green, blue, alpha, row by row
};
