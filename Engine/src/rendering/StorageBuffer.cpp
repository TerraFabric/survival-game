#include "vox/rendering/StorageBuffer.h"

#include <glad/gl.h>

namespace vox
{
    StorageBuffer::StorageBuffer()
    {
        glCreateBuffers(1, &m_ID);
    }

    StorageBuffer::~StorageBuffer()
    {
        glDeleteBuffers(1, &m_ID);
    }

    void StorageBuffer::SetData(const void *data, std::size_t bytes)
    {
        if (bytes > 0) glNamedBufferData(m_ID, static_cast<GLsizeiptr>(bytes), data, GL_STREAM_DRAW); // it changes each frame
    }

    void StorageBuffer::Bind(unsigned int slot) const
    {
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, slot, m_ID);
    }
}
