#pragma once

#include "vox/rendering/Texture.h"

#include <cstddef>
#include <memory>
#include <string>

namespace vox
{
    // Reads an image, such as a .png or .jpg file. Throws a std::runtime_error if it can't.
    std::shared_ptr<Texture> LoadTexture(const std::string& path);

    // The same for an image file that is already in memory, such as one inside a .glb file. The name is for the error.
    std::shared_ptr<Texture> ReadTexture(const unsigned char* file, std::size_t size, const std::string& name);
}
