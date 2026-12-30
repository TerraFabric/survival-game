#pragma once

#include "vox/core/ClientOnly.h"

#include <cstddef>

namespace vox
{
    // A list of data on the graphics card, of any length, that a shader can read.
    class StorageBuffer
    {
    public:
        StorageBuffer();
        ~StorageBuffer();
        StorageBuffer(const StorageBuffer &) = delete;
        StorageBuffer &operator=(const StorageBuffer &) = delete;

        void SetData(const void *data, std::size_t bytes); // replaces all of it
        void Bind(unsigned int slot) const;                // for "layout(std430, binding = slot) buffer" in a shader

    private:
        unsigned int m_ID = 0;
    };
}
