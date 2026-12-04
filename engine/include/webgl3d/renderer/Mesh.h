#pragma once

#include "webgl3d/gl/Buffer.h"

#include <glm/glm.hpp>

#include <cstdint>
#include <vector>

namespace webgl3d {

// Formatul standard al unui varf in engine. Locatiile atributelor in shadere:
//   layout(location = 0) in vec3 aPosition;
//   layout(location = 1) in vec3 aNormal;
//   layout(location = 2) in vec2 aTexCoords;
//   layout(location = 3) in vec3 aTangent;
//   layout(location = 4) in vec4 aColor;
struct Vertex {
    glm::vec3 position{0.0f};
    glm::vec3 normal{0.0f, 1.0f, 0.0f};
    glm::vec2 texCoords{0.0f};
    glm::vec3 tangent{1.0f, 0.0f, 0.0f};
    glm::vec4 color{1.0f};
};

// Datele unui mesh pe CPU (varfuri + indici). Pot fi modificate inainte de a crea Mesh-ul.
struct MeshData {
    std::vector<Vertex> vertices;
    std::vector<std::uint32_t> indices;

    // Recalculeaza normalele ca medie a normalelor triunghiurilor vecine.
    void ComputeNormals();
    // Calculeaza tangentele din coordonatele de textura (necesare pentru normal mapping).
    void ComputeTangents();
};

// Mesh incarcat pe GPU (VAO + VBO + EBO). Poate fi doar mutat.
class Mesh {
public:
    Mesh() = default;
    explicit Mesh(const MeshData& data, unsigned int primitive = 0x0004 /* GL_TRIANGLES */);

    Mesh(Mesh&&) noexcept = default;
    Mesh& operator=(Mesh&&) noexcept = default;

    void Draw() const;
    void DrawInstanced(int instanceCount) const;

    // Actualizeaza varfurile (acelasi numar), de exemplu pentru teren sau apa calculate pe CPU.
    void UpdateVertices(const std::vector<Vertex>& vertices);

    const gl::VertexArray& Vao() const { return vao; }
    std::size_t IndexCount() const { return indexCount; }
    std::size_t VertexCount() const { return vertexCount; }

private:
    gl::VertexArray vao;
    gl::Buffer vbo;
    gl::Buffer ebo;
    std::size_t indexCount = 0;
    std::size_t vertexCount = 0;
    unsigned int primitive = 0x0004;
};

} // namespace webgl3d
