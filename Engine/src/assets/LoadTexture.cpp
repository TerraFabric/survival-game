#include "vox/assets/LoadTexture.h"

#define STB_IMAGE_IMPLEMENTATION // the library is a single header. This puts its code in this file
#include <stb_image.h>

#include <fstream>
#include <iterator>
#include <stdexcept>
#include <vector>

namespace vox
{
    std::shared_ptr<Texture> LoadTexture(const std::string &path)
    {
        std::ifstream file(path, std::ios::binary);
        if (!file.is_open()) throw std::runtime_error("Failed to open image: " + path);

        const std::vector<char> bytes{std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
        return ReadTexture(reinterpret_cast<const unsigned char *>(bytes.data()), bytes.size(), path);
    }

    std::shared_ptr<Texture> ReadTexture(const unsigned char *file, std::size_t size, const std::string &name)
    {
        glm::ivec2 imageSize;
        const int channels = 4; // also for images without alpha
        const std::unique_ptr<stbi_uc, decltype(&stbi_image_free)> pixels(
            stbi_load_from_memory(file, static_cast<int>(size), &imageSize.x, &imageSize.y, nullptr, channels), stbi_image_free);
        if (!pixels) throw std::runtime_error("Failed to read image: " + name + " (" + stbi_failure_reason() + ")");

        return std::make_shared<Texture>(imageSize, pixels.get());
    }
}
