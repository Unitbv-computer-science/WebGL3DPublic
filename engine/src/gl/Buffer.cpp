#include "webgl3d/gl/Buffer.h"

#include <GLES3/gl3.h>

#include <utility>

namespace webgl3d::gl {

Buffer::Buffer(unsigned int bufferTarget)
    : target(bufferTarget)
{
    glGenBuffers(1, &id);
}

Buffer::~Buffer()
{
    if (id) {
        glDeleteBuffers(1, &id);
    }
}

Buffer::Buffer(Buffer&& other) noexcept
    : id(std::exchange(other.id, 0u)), target(other.target), size(std::exchange(other.size, std::size_t{0}))
{
}

Buffer& Buffer::operator=(Buffer&& other) noexcept
{
    if (this != &other) {
        if (id) {
            glDeleteBuffers(1, &id);
        }
        id = std::exchange(other.id, 0u);
        target = other.target;
        size = std::exchange(other.size, std::size_t{0});
    }
    return *this;
}

void Buffer::Bind() const
{
    glBindBuffer(target, id);
}

void Buffer::SetData(const void* data, std::size_t sizeInBytes, unsigned int usage)
{
    Bind();
    glBufferData(target, static_cast<GLsizeiptr>(sizeInBytes), data, usage);
    size = sizeInBytes;
}

void Buffer::SetSubData(const void* data, std::size_t sizeInBytes, std::size_t offset)
{
    Bind();
    glBufferSubData(target, static_cast<GLintptr>(offset), static_cast<GLsizeiptr>(sizeInBytes), data);
}

VertexArray::VertexArray()
{
    glGenVertexArrays(1, &id);
}

VertexArray::~VertexArray()
{
    if (id) {
        glDeleteVertexArrays(1, &id);
    }
}

VertexArray::VertexArray(VertexArray&& other) noexcept
    : id(std::exchange(other.id, 0u))
{
}

VertexArray& VertexArray::operator=(VertexArray&& other) noexcept
{
    if (this != &other) {
        if (id) {
            glDeleteVertexArrays(1, &id);
        }
        id = std::exchange(other.id, 0u);
    }
    return *this;
}

void VertexArray::Bind() const
{
    glBindVertexArray(id);
}

void VertexArray::Unbind()
{
    glBindVertexArray(0);
}

void VertexArray::SetAttribute(unsigned int location, int components, std::size_t stride, std::size_t offset) const
{
    glEnableVertexAttribArray(location);
    glVertexAttribPointer(location, components, GL_FLOAT, GL_FALSE, static_cast<GLsizei>(stride),
                          reinterpret_cast<const void*>(offset));
}

} // namespace webgl3d::gl
