#pragma once

#include <cstddef>
#include <span>

namespace webgl3d::gl {

// Buffer OpenGL (VBO, EBO, UBO...). Detine obiectul GPU; poate fi doar mutat.
//
//   gl::Buffer vbo(GL_ARRAY_BUFFER);
//   vbo.SetData(std::span(vertices), GL_STATIC_DRAW);
class Buffer {
public:
    Buffer() = default;
    explicit Buffer(unsigned int target);
    ~Buffer();

    Buffer(const Buffer&) = delete;
    Buffer& operator=(const Buffer&) = delete;
    Buffer(Buffer&& other) noexcept;
    Buffer& operator=(Buffer&& other) noexcept;

    void Bind() const;
    void SetData(const void* data, std::size_t sizeInBytes, unsigned int usage);
    void SetSubData(const void* data, std::size_t sizeInBytes, std::size_t offset = 0);

    template <typename T>
    void SetData(std::span<const T> data, unsigned int usage)
    {
        SetData(data.data(), data.size_bytes(), usage);
    }

    unsigned int Id() const { return id; }
    unsigned int Target() const { return target; }
    std::size_t Size() const { return size; }

private:
    unsigned int id = 0;
    unsigned int target = 0;
    std::size_t size = 0;
};

// Vertex Array Object: retine cum se citesc atributele din VBO-uri.
class VertexArray {
public:
    VertexArray();
    ~VertexArray();

    VertexArray(const VertexArray&) = delete;
    VertexArray& operator=(const VertexArray&) = delete;
    VertexArray(VertexArray&& other) noexcept;
    VertexArray& operator=(VertexArray&& other) noexcept;

    void Bind() const;
    static void Unbind();

    // Descrie atributul 'location' (float-uri) din buffer-ul legat in acel moment la GL_ARRAY_BUFFER.
    // Exemplu: SetAttribute(0, 3, sizeof(Vertex), offsetof(Vertex, position));
    void SetAttribute(unsigned int location, int components, std::size_t stride, std::size_t offset) const;

    unsigned int Id() const { return id; }

private:
    unsigned int id = 0;
};

} // namespace webgl3d::gl
